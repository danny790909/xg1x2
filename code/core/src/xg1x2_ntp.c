/**
 * @file xg1x2_ntp.c
 * @brief NTP 时间同步模块实现
 *
 * 实现策略：
 *   - 使用系统自带工具（ntpdate / sntp / chronyc）执行 NTP 同步
 *   - 后台线程定期同步（首次同步后每 10 分钟一次）
 *   - 时区通过 symlink /etc/localtime 实现
 *
 * 依赖（Buildroot 中启用）：
 *   CONFIG_PACKAGE_NTPDATE=y  （推荐，最小）
 *   或 CONFIG_PACKAGE_CHRONY=y
 *   或 CONFIG_PACKAGE_SYSTEMD_TIMESYNCD=y
 */

#define _POSIX_C_SOURCE 199309L
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <sys/time.h>
#include <time.h>
#include <pthread.h>
#include <errno.h>
#include <sys/stat.h>

#include "../inc/xg1x2_ntp.h"
#include "../inc/xg1x2_common.h"
#include "../../log/inc/xg1x2_log.h"

/* ============================================
 * 配置常量
 * ============================================ */
#define NTP_SYNC_INTERVAL_SEC   600   /* 10 分钟同步一次 */
#define NTP_TIMEOUT_SEC         15    /* 单次同步超时 */
#define NTP_RETRY_INTERVAL_SEC  30    /* 失败重试间隔 */
#define NTP_MAX_RETRIES         3

/* ============================================
 * 全局变量
 * ============================================ */
static volatile int      g_ntp_running      = 0;
static pthread_t         g_ntp_thread;
static pthread_mutex_t   g_ntp_mutex       = PTHREAD_MUTEX_INITIALIZER;

static char              g_ntp_server[64]  = "pool.ntp.org";
static char              g_timezone[32]     = "Asia/Tokyo";
static volatile int      g_ntp_enabled      = 1;
static volatile int      g_ntp_synced       = 0;
static int               g_ntp_last_offset  = 0;
static time_t            g_ntp_last_sync_time = 0;
static int               g_ntp_interval_sec = 600;
static int               g_ntp_retry_count  = 0;
static volatile xg_ntp_state_t g_ntp_state = XG_NTP_STATE_IDLE;

/* ============================================
 * 内部函数
 * ============================================ */

/**
 * @brief 设置本地时区（通过 /etc/localtime symlink）
 * @param tz 时区名，如 "Asia/Tokyo"、"UTC"
 * @return 0 成功，负值失败
 */
static int set_timezone_internal(const char *tz)
{
    if (!tz || !tz[0]) {
        return XG_ERR_INVALID_PARAM;
    }

    /* 检查时区文件是否存在 */
    char tz_path[128];
    snprintf(tz_path, sizeof(tz_path), "/usr/share/zoneinfo/%s", tz);
    if (access(tz_path, R_OK) != 0) {
        /* 尝试常见变体 */
        snprintf(tz_path, sizeof(tz_path), "/usr/share/zoneinfo/Asia/%s", tz);
        if (access(tz_path, R_OK) != 0) {
            printf("[NTP] Timezone file not found: %s\n", tz);
            return XG_ERR;
        }
    }

    /* 备份原时区链接 */
    rename("/etc/localtime", "/etc/localtime.bak");

    /* 创建新的时区 symlink */
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "ln -sf %s /etc/localtime", tz_path);
    int r = system(cmd);

    if (r == 0) {
        strncpy(g_timezone, tz, sizeof(g_timezone) - 1);
        g_timezone[sizeof(g_timezone) - 1] = '\0';
        printf("[NTP] Timezone set to: %s\n", tz);
        return XG_OK;
    } else {
        /* 恢复备份 */
        rename("/etc/localtime.bak", "/etc/localtime");
        printf("[NTP] Failed to set timezone: %s\n", tz);
        return XG_ERR;
    }
}

/**
 * @brief 执行一次 NTP 同步（调用系统工具）
 * @return 0 成功，负值失败
 *
 * 优先使用 ntpdate，其次使用 sntp，最后尝试 chronyc
 */
static int ntp_sync(void)
{
    char cmd[256];
    int ret = XG_ERR;
    int offset_ms = 0;

    pthread_mutex_lock(&g_ntp_mutex);
    char server[64];
    strncpy(server, g_ntp_server, sizeof(server) - 1);
    server[sizeof(server) - 1] = '\0';
    pthread_mutex_unlock(&g_ntp_mutex);

    printf("[NTP] Syncing with server: %s ...\n", server);

    g_ntp_state = XG_NTP_STATE_SYNCING;

    /*
     * 方法1: ntpdate（最常用，推荐）
     * ntpdate -b <server>   -b 强制步进调整（不用 adjtime）
     * 输出格式: "23 Mar 12:34:56 ntpdate[1234]: step time server offset offset_sec sec"
     */
    printf("[NTP] Trying: ntpdate -b %s\n", server);
    /* 优先用 timeout 限制时间；ntpdate 无响应时用 SIGALRM 超时兜底 */
    /* 停止 chrony 释放 UDP 123 端口，再调用 ntpdate */
    snprintf(cmd, sizeof(cmd),
             "timeout %d bash -c 'pkill -9 chronyd 2>/dev/null; sleep 0.3; ntpdate -b %s' 2>&1 || ntpdate -b %s 2>&1",
             NTP_TIMEOUT_SEC, server, server);
    FILE *fp = popen(cmd, "r");
    if (fp) {
        char line[256] = {0};
        char output[512] = {0};
        while (fgets(line, sizeof(line), fp)) {
            strncat(output, line, sizeof(output) - strlen(output) - 1);
            /* 解析 offset */
            char *p = strstr(line, "offset");
            if (p) {
                double off;
                if (sscanf(p, "offset %lf", &off) == 1) {
                    offset_ms = (int)(off * 1000);
                }
            }
        }
        int status = pclose(fp);
        printf("[NTP] ntpdate output: %s", output);

        if (status == 0) {
            ret = XG_OK;
            printf("[NTP] ntpdate succeeded (offset=%d ms)\n", offset_ms);
        } else {
            printf("[NTP] ntpdate failed (status=%d)\n", WEXITSTATUS(status));
        }
    }

    /*
     * 方法2: sntp（ntpdate 的替代，比 ntpdate 更轻量）
     * 输出格式: "sntp 192.168.1.1
     *           2026-03-23 12:00:00.123456 (+0800 +0.001234567 s)"
     */
    if (ret != XG_OK) {
        printf("[NTP] Trying: sntp %s\n", server);
        snprintf(cmd, sizeof(cmd),
                 "timeout %d sntp %s 2>&1",
                 NTP_TIMEOUT_SEC, server);

        fp = popen(cmd, "r");
        if (fp) {
            char line[256] = {0};
            char output[512] = {0};
            while (fgets(line, sizeof(line), fp)) {
                strncat(output, line, sizeof(output) - strlen(output) - 1);
                /* 解析 offset: (+0800 +0.001234567 s) */
                char *p = strstr(line, "+0.");
                if (!p) p = strstr(line, "-0.");
                if (p) {
                    double off;
                    if (sscanf(p, "%lf s", &off) == 1) {
                        offset_ms = (int)(off * 1000);
                    }
                }
            }
            int status = pclose(fp);
            printf("[NTP] sntp output: %s", output);

            if (status == 0) {
                ret = XG_OK;
                printf("[NTP] sntp succeeded (offset=%d ms)\n", offset_ms);
            } else {
                printf("[NTP] sntp failed (status=%d)\n", WEXITSTATUS(status));
            }
        }
    }

    /*
     * 方法3: chronyc（chrony 套件）
     * chronyd 已在运行则用 chronyc makestep 步进时钟
     * chronyd 未运行则用 chronyd -q 单次模式
     */
    if (ret != XG_OK) {
        /* 用完整 PATH，确保 popen 子 shell 能找到 chronyc */
        printf("[NTP] Trying: chronyc makestep\n");
        snprintf(cmd, sizeof(cmd),
                 "timeout %d bash -c 'PATH=$PATH:/usr/sbin:/sbin chronyc makestep' 2>&1",
                 NTP_TIMEOUT_SEC);

        fp = popen(cmd, "r");
        if (fp) {
            char line[256];
            int step_ok = 0;
            while (fgets(line, sizeof(line), fp)) {
                printf("[NTP] chronyc: %s", line);
                if (strstr(line, "200 OK") || strstr(line, "Step") || strstr(line, "step")) {
                    step_ok = 1;
                }
            }
            int status = pclose(fp);
            if (step_ok || status == 0) {
                ret = XG_OK;
                offset_ms = 0;  /* chronyc 不直接返回 offset */
                printf("[NTP] chronyc makestep succeeded\n");
            } else {
                printf("[NTP] chronyc makestep failed (status=%d)\n", WEXITSTATUS(status));
            }
        }

        /* chronyd -q 单次模式（chronyd 未运行时使用） */
        if (ret != XG_OK) {
            printf("[NTP] Trying: chronyd -q (single-shot)\n");
            snprintf(cmd, sizeof(cmd),
                     "timeout %d bash -c 'PATH=$PATH:/usr/sbin:/sbin /usr/sbin/chronyd -q \'server %s iburst\'' 2>&1",
                     NTP_TIMEOUT_SEC, server);

            fp = popen(cmd, "r");
            if (fp) {
                char line[256];
                while (fgets(line, sizeof(line), fp)) {
                    printf("[NTP] chronyd -q: %s", line);
                }
                int status = pclose(fp);
                if (status == 0) {
                    ret = XG_OK;
                    printf("[NTP] chronyd -q succeeded\n");
                } else {
                    printf("[NTP] chronyd -q failed (status=%d)\n", WEXITSTATUS(status));
                }
            }
        }
    }

    /* 更新状态 */
    if (ret == XG_OK) {
        g_ntp_last_offset = offset_ms;
        g_ntp_last_sync_time = time(NULL);
        g_ntp_synced = 1;
        g_ntp_state  = XG_NTP_STATE_OK;
        g_ntp_retry_count = 0;

        xg_log(XG_LOG_INFO, LOG_SOURCE_SYSTEM,
               "NTP sync OK: server=%s offset=%d ms",
               server, offset_ms);
    } else {
        g_ntp_state = XG_NTP_STATE_FAILED;
        printf("[NTP] All NTP methods failed for server: %s\n", server);
    }

    return ret;
}

/**
 * @brief NTP 后台线程
 */
static void* ntp_thread(void *arg)
{
    (void)arg;
    printf("[NTP] Thread started (interval=%ds)\n", g_ntp_interval_sec);

    /* 启动时立即同步一次 */
    ntp_sync();

    while (g_ntp_running) {
        sleep(g_ntp_interval_sec);
        if (!g_ntp_running) break;

        pthread_mutex_lock(&g_ntp_mutex);
        int enabled = g_ntp_enabled;
        pthread_mutex_unlock(&g_ntp_mutex);

        if (!enabled) {
            g_ntp_state = XG_NTP_STATE_DISABLED;
            continue;
        }

        int r = ntp_sync();
        if (r != XG_OK) {
            g_ntp_retry_count++;
            printf("[NTP] Sync failed, retry %d/%d\n",
                   g_ntp_retry_count, NTP_MAX_RETRIES);
            if (g_ntp_retry_count >= NTP_MAX_RETRIES) {
                printf("[NTP] Max retries reached, will retry after next interval\n");
                g_ntp_retry_count = 0;
            }
        }
    }

    printf("[NTP] Thread exiting\n");
    return NULL;
}

/* ============================================
 * 公开接口实现
 * ============================================ */

int xg_ntp_init(const char *server, const char *timezone, int interval_sec)
{
    pthread_mutex_lock(&g_ntp_mutex);

    if (server && server[0]) {
        strncpy(g_ntp_server, server, sizeof(g_ntp_server) - 1);
        g_ntp_server[sizeof(g_ntp_server) - 1] = '\0';
    }

    if (timezone && timezone[0]) {
        strncpy(g_timezone, timezone, sizeof(g_timezone) - 1);
        g_timezone[sizeof(g_timezone) - 1] = '\0';
    }

    /* 同步间隔：配置文件优先，否则默认10分钟 */
    if (interval_sec > 0) {
        g_ntp_interval_sec = interval_sec;
    } else {
        g_ntp_interval_sec = NTP_SYNC_INTERVAL_SEC;
    }

    /* 设置时区 */
    set_timezone_internal(g_timezone);

    g_ntp_running = 1;
    g_ntp_enabled = 1;
    g_ntp_state   = XG_NTP_STATE_SYNCING;

    pthread_mutex_unlock(&g_ntp_mutex);

    /* 创建后台同步线程 */
    int ret = pthread_create(&g_ntp_thread, NULL, ntp_thread, NULL);
    if (ret != 0) {
        printf("[NTP] pthread_create() failed: %s\n", strerror(ret));
        g_ntp_running = 0;
        return XG_ERR;
    }

    pthread_detach(g_ntp_thread);
    printf("[NTP] Initialized: server=%s, timezone=%s\n", g_ntp_server, g_timezone);
    return XG_OK;
}

void xg_ntp_stop(void)
{
    g_ntp_running = 0;
    printf("[NTP] Stopped\n");
}

int xg_ntp_sync_once(void)
{
    return ntp_sync();
}

void xg_ntp_set_server(const char *server)
{
    if (!server || !server[0]) return;

    pthread_mutex_lock(&g_ntp_mutex);
    strncpy(g_ntp_server, server, sizeof(g_ntp_server) - 1);
    g_ntp_server[sizeof(g_ntp_server) - 1] = '\0';
    pthread_mutex_unlock(&g_ntp_mutex);

    printf("[NTP] Server set to: %s\n", server);
    /* 立即触发一次同步 */
    ntp_sync();
}

int xg_ntp_set_timezone(const char *tz)
{
    int ret = set_timezone_internal(tz);
    if (ret == XG_OK) {
        xg_log(XG_LOG_INFO, LOG_SOURCE_SYSTEM, "Timezone changed to: %s", tz);
    }
    return ret;
}

void xg_ntp_get_info(xg_ntp_info_t *info)
{
    if (!info) return;

    pthread_mutex_lock(&g_ntp_mutex);
    memset(info, 0, sizeof(xg_ntp_info_t));
    strncpy(info->server, g_ntp_server, sizeof(info->server) - 1);
    strncpy(info->timezone, g_timezone, sizeof(info->timezone) - 1);
    info->enabled         = g_ntp_enabled;
    info->synced          = g_ntp_synced;
    info->interval_sec    = g_ntp_interval_sec;
    info->last_offset_ms = g_ntp_last_offset;
    info->last_sync_time  = g_ntp_last_sync_time;
    info->retry_count     = g_ntp_retry_count;
    info->state           = g_ntp_state;
    pthread_mutex_unlock(&g_ntp_mutex);
}

void xg_ntp_enable(int enable)
{
    pthread_mutex_lock(&g_ntp_mutex);
    g_ntp_enabled = enable;
    pthread_mutex_unlock(&g_ntp_mutex);
    printf("[NTP] %s\n", enable ? "Enabled" : "Disabled");
}

void xg_ntp_set_interval(int interval_sec)
{
    if (interval_sec <= 0) interval_sec = 600;
    pthread_mutex_lock(&g_ntp_mutex);
    g_ntp_interval_sec = interval_sec;
    pthread_mutex_unlock(&g_ntp_mutex);
    printf("[NTP] Sync interval set to %d seconds\n", interval_sec);
}
