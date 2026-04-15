/**
 * @file xg1x2_ntp.c
 * @brief NTP 时间同步模块实现
 *
 * 实现策略：
 *   - 依赖系统 chronyd 守护进程进行时间同步（chrony 默认使用 pool.ntp.org）
 *   - 每次同步通过 chronyc makestep 触发立即步进
 *   - 时区通过 symlink /etc/localtime 实现
 *
 * 依赖：
 *   CONFIG_PACKAGE_CHRONY=y  （chronyd 守护进程）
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
#include <sys/wait.h>

#include "../inc/xg1x2_ntp.h"
#include "../inc/xg1x2_common.h"
#include "../../log/inc/xg1x2_log.h"

/* ============================================
 * 全局变量
 * ============================================ */
static pthread_mutex_t   g_ntp_mutex = PTHREAD_MUTEX_INITIALIZER;
static char              g_ntp_server[64] = "pool.ntp.org";
static char              g_timezone[32] = "Asia/Tokyo";
static int               g_ntp_synced    = 0;
static int               g_ntp_last_offset = 0;
static time_t            g_ntp_last_sync_time = 0;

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
    if (!tz || !tz[0])
        return XG_ERR_INVALID_PARAM;

    char tz_path[128];
    snprintf(tz_path, sizeof(tz_path), "/usr/share/zoneinfo/%s", tz);
    if (access(tz_path, R_OK) != 0) {
        snprintf(tz_path, sizeof(tz_path), "/usr/share/zoneinfo/Asia/%s", tz);
        if (access(tz_path, R_OK) != 0) {
            printf("[NTP] Timezone file not found: %s\n", tz);
            return XG_ERR;
        }
    }

    rename("/etc/localtime", "/etc/localtime.bak");
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "ln -sf %s /etc/localtime", tz_path);
    if (system(cmd) == 0) {
        strncpy(g_timezone, tz, sizeof(g_timezone) - 1);
        g_timezone[sizeof(g_timezone) - 1] = '\0';
        printf("[NTP] Timezone set to: %s\n", tz);
        return XG_OK;
    } else {
        rename("/etc/localtime.bak", "/etc/localtime");
        printf("[NTP] Failed to set timezone: %s\n", tz);
        return XG_ERR;
    }
}

/* ============================================
 * 公开接口实现
 * ============================================ */

/**
 * @brief 初始化 NTP 模块（仅设置时区，不启动线程）
 * @param server  未使用（保留参数兼容）
 * @param timezone 时区
 * @param interval_sec 未使用（保留参数兼容）
 */
int xg_ntp_init(const char *server, const char *timezone, int interval_sec)
{
    (void)interval_sec;

    pthread_mutex_lock(&g_ntp_mutex);
    if (timezone && timezone[0]) {
        strncpy(g_timezone, timezone, sizeof(g_timezone) - 1);
        g_timezone[sizeof(g_timezone) - 1] = '\0';
    }
    if (server && server[0]) {
        strncpy(g_ntp_server, server, sizeof(g_ntp_server) - 1);
        g_ntp_server[sizeof(g_ntp_server) - 1] = '\0';
    }
    set_timezone_internal(g_timezone);
    pthread_mutex_unlock(&g_ntp_mutex);

    printf("[NTP] Initialized: server=%s timezone=%s (chronyc handles sync)\n",
           g_ntp_server, g_timezone);
    return XG_OK;
}

void xg_ntp_stop(void)
{
    printf("[NTP] Stopped\n");
}

/**
 * @brief 立即执行一次 NTP 同步（调用 chronyc makestep）
 * @return 0 成功，负值失败
 */
int xg_ntp_sync_once(void)
{
    pthread_mutex_lock(&g_ntp_mutex);
    printf("[NTP] Syncing via chronyc makestep...\n");
    pthread_mutex_unlock(&g_ntp_mutex);

    char cmd[128];
    snprintf(cmd, sizeof(cmd),
             "timeout 10 /usr/bin/chronyc makestep > /dev/null 2>&1");

    int ret = system(cmd);

    if (ret == 0) {
        pthread_mutex_lock(&g_ntp_mutex);
        g_ntp_synced = 1;
        g_ntp_last_sync_time = time(NULL);
        pthread_mutex_unlock(&g_ntp_mutex);

        xg_log(XG_LOG_INFO, LOG_SOURCE_SYSTEM,
               "NTP sync OK: via chronyc makestep");
        return XG_OK;
    } else {
        xg_log(XG_LOG_WARN, LOG_SOURCE_SYSTEM,
               "NTP sync failed: chronyc makestep returned %d", WEXITSTATUS(ret));
        return XG_ERR;
    }
}

int xg_ntp_set_timezone(const char *tz)
{
    int ret = set_timezone_internal(tz);
    if (ret == XG_OK) {
        xg_log(XG_LOG_INFO, LOG_SOURCE_SYSTEM,
               "Timezone changed to: %s", tz);
    }
    return ret;
}

/**
 * @brief 设置 NTP 服务器地址（仅更新内存缓存）
 * @param ns NTP 服务器域名或 IP（如 "pool.ntp.org"）
 * @return 0 成功，负值失败
 */
int xg_ntp_set_ntpserver(const char *ns)
{
    if (!ns || !ns[0]) return -2;


    pthread_mutex_lock(&g_ntp_mutex);
    strncpy(g_ntp_server, ns, sizeof(g_ntp_server) - 1);
    g_ntp_server[sizeof(g_ntp_server) - 1] = '\0';
    pthread_mutex_unlock(&g_ntp_mutex);


    return 0;
}




/**
 * @brief 获取 NTP 状态信息（从 chronyc tracking 读取）
 * @param info 输出缓冲区
 */
void xg_ntp_get_info(xg_ntp_info_t *info)
{
    if (!info) return;

    pthread_mutex_lock(&g_ntp_mutex);
    memset(info, 0, sizeof(xg_ntp_info_t));
    strncpy(info->ntp_server, g_ntp_server, sizeof(info->ntp_server) - 1);
    strncpy(info->timezone, g_timezone, sizeof(info->timezone) - 1);
    info->synced          = g_ntp_synced;
    info->last_offset_ms = g_ntp_last_offset;
    info->last_sync_time  = g_ntp_last_sync_time;
    pthread_mutex_unlock(&g_ntp_mutex);

    /* 尝试从 chronyc tracking 读取更多状态 */
    FILE *fp = popen("/usr/bin/chronyc tracking 2>/dev/null", "r");
    if (fp) {
        char line[256];
        while (fgets(line, sizeof(line), fp)) {
            if (strstr(line, "Stratum") && sscanf(line, "%*s %*s %d", &info->interval_sec) == 1) {
                /* interval_sec 字段复用：存放 Stratum */
            }
            if (strstr(line, "Leap status") && strstr(line, "Normal")) {
                info->state = XG_NTP_STATE_OK;
            }
        }
        pclose(fp);
    }
}
