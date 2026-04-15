/**
 * @file xg1x2_upgrade.c
 * @brief XG1X2 升级模块实现
 *
 * 分工：
 *   - 下载（do_download）：我们实现（SCP/TFTP）
 *   - 验证（do_verify）：同事实现，通过回调注入
 *   - 执行（do_apply）：同事实现，通过回调注入
 *   - 重启（reboot）：我们实现
 */

#define _POSIX_C_SOURCE 199309L
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/sysinfo.h>
#include <errno.h>
#include <stdarg.h>
#include <sys/reboot.h>
#include <linux/reboot.h>
#include <sys/wait.h>

#include "../inc/xg1x2_upgrade.h"
#include "../../core/inc/xg1x2_common.h"
#include "../../log/inc/xg1x2_log.h"

/* ============================================
 * 全局变量前向声明（定义在下面）
 * ============================================ */
static xg_upgrade_status_t  g_upg_status;
static pthread_mutex_t       g_upg_mutex = PTHREAD_MUTEX_INITIALIZER;
static volatile int          g_upg_cancelled = 0;
static xg_upg_progress_cb   g_progress_cb = NULL;

/* ============================================
 * 进度更新
 * ============================================ */
static int update_progress(int percent)
{
    pthread_mutex_lock(&g_upg_mutex);
    g_upg_status.progress = percent;
    pthread_mutex_unlock(&g_upg_mutex);
    if (g_progress_cb) {
        g_progress_cb(percent);
    }
    return XG_OK;
}

/* ============================================
 * 带超时的命令执行
 * 使用 timeout 命令包装 popen，超时时强制终止子进程
 * @return 退出码，-1=超时，-2=启动失败，127=命令不存在
 * ============================================ */
static int run_cmd_with_timeout(const char *cmd, int timeout_sec)
{
    char full_cmd[640];
    snprintf(full_cmd, sizeof(full_cmd),
             "timeout %d sh -c '%s' 2>&1",
             timeout_sec, cmd);

    FILE *fp = popen(full_cmd, "r");
    if (!fp) {
        printf("[Upgrade-CMD] popen failed: %s\n", strerror(errno));
        return -2;
    }

    char line[256];
    int exit_code = -2;
    time_t start = time(NULL);

    /* 循环读输出，每秒检查一次超时 */
    while (1) {
        struct timeval tv;
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(fileno(fp), &rfds);
        tv.tv_sec = 1;
        tv.tv_usec = 0;

        int sel = select(fileno(fp) + 1, &rfds, NULL, NULL, &tv);
        if (sel > 0 && FD_ISSET(fileno(fp), &rfds)) {
            while (fgets(line, sizeof(line), fp)) {
                printf("[Upgrade-CMD] %s", line);
            }
            if (feof(fp)) {
                int status = pclose(fp);
                exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
                break;
            }
        }

        if (time(NULL) - start >= timeout_sec) {
            printf("[Upgrade-CMD] Command timed out after %ds\n", timeout_sec);
            pclose(fp);
            exit_code = -1;
            break;
        }
    }

    if (exit_code == 124) return -1;  /* timeout 命令自己超时 */
    return exit_code;
}
#define XG_UPG_BASE_DIR      XG_UDISK_ROOT "/upgrade"
#define XG_UPG_PKG_DIR       XG_UPG_BASE_DIR "/pkg"
#define XG_UPG_TMP_DIR       XG_UPG_BASE_DIR "/tmp"

/* 默认升级包文件 */
#define XG_UPG_PKG_DEFAULT   XG_UPG_PKG_DIR "/upgrade.bin"

/* ============================================
 * 全局状态
 * ============================================ */
/* g_upg_status, g_upg_mutex, g_upg_cancelled, g_progress_cb 在文件开头已声明 */
static volatile int          g_upg_initialized = 0;
static xg_upg_verify_fn     g_verify_fn       = NULL;
static xg_upg_apply_fn      g_apply_fn        = NULL;
static char                 g_last_local_name[64] = {0};

/* ============================================
 * 内部函数声明
 * ============================================ */
static int ensure_dirs(void);
static int do_download(const char *url, const char *local_name);
static int get_partition_from_env(char *active, char *standby, int len);

/* 同事实现的解包+验证（A/B双分区dd写入）回调 */
/* lx_do_unpack_and_verify / lx_do_apply 已移除（死代码） */

/* 回滚计数器检查（10分钟定时器） */
static void* rollback_timer_thread(void *arg);
static int check_rollback_count(void);
static int write_uboot_env(const char *key, const char *value);
static int read_uboot_env(const char *key, char *buf, int buflen);

/* ============================================
 * 错误码描述
 * ============================================ */

/* ---- do_verify() 正数错误码文字映射 ---- */
const char* xg1x2_verify_strerror(int err_code)
{
    static const char* g_verify_err_strings[] = {
        [0]  = "OK",
        [1]  = "Invalid arguments(1)",
        [2]  = "Cannot open file(2)",
        [3]  = "Failed to read info(3)",
        [4]  = "Cannot create temp info file(4)",
        [5]  = "Info file incomplete(5)",
        [6]  = "Cannot create temp package file(6)",
        [7]  = "Failed to parse info file(7)",
        [8]  = "MD5 mismatch (package corrupted)(8)",
        [9]  = "Insufficient disk space(9)",
        [10] = "Tar extraction failed(10)",
        [11] = "File verification failed(11)",
    };

    if (err_code < 0 || err_code >= (int)(sizeof(g_verify_err_strings)/sizeof(g_verify_err_strings[0]))) {
        return "Verify: Unknown error";
    }
    return g_verify_err_strings[err_code] ? g_verify_err_strings[err_code] : "Verify: Unknown error";
}

/* ---- do_apply() 正数错误码文字映射 ---- */
const char* xg1x2_upgrade_strerror(int err_code)
{
    static const char* g_apply_err_strings[] = {
        [0] = "OK",
        [1] = "dd write failed(1)",
        [2] = "Failed to read UBoot env(2)",
        [3] = "Failed to write UBoot env(3)",
        [4] = "Failed to delete temp file(4)",
    };

    if (err_code < 0) {
        return "Apply: Unknown error";
    }
    if (err_code >= (int)(sizeof(g_apply_err_strings)/sizeof(g_apply_err_strings[0]))) {
        return "Apply: Unknown error";
    }
    return g_apply_err_strings[err_code] ? g_apply_err_strings[err_code] : "Apply: Unknown error";
}

/* ============================================
 * 同事回调注册
 * ============================================ */
void xg1x2_upgrade_set_verify_callback(xg_upg_verify_fn fn)
{
    g_verify_fn = fn;
    printf("[Upgrade] Verify callback registered\n");
}

void xg1x2_upgrade_set_apply_callback(xg_upg_apply_fn fn)
{
    g_apply_fn = fn;
    printf("[Upgrade] Apply callback registered\n");
}

void xg1x2_upgrade_set_pkg_info(const xg_upgrade_pkg_info_t *info)
{
    if (!info) return;
    pthread_mutex_lock(&g_upg_mutex);
    memcpy(&g_upg_status.pkg_info, info, sizeof(xg_upgrade_pkg_info_t));
    pthread_mutex_unlock(&g_upg_mutex);
    printf("[Upgrade] Package info updated: version=%s, build=%s\n",
           info->version, info->build_date);
}

/* ============================================
 * 模块初始化
 * ============================================ */
int xg1x2_upgrade_init(void)
{
    pthread_mutex_lock(&g_upg_mutex);

    if (g_upg_initialized) {
        pthread_mutex_unlock(&g_upg_mutex);
        return XG_UPG_OK;
    }

    ensure_dirs();

    memset(&g_upg_status, 0, sizeof(g_upg_status));
    g_upg_status.state = XG_UPG_STATE_IDLE;
    g_upg_status.progress = 0;
    get_partition_from_env(g_upg_status.current_partition,
                           g_upg_status.standby_partition,
                           sizeof(g_upg_status.current_partition));

    g_upg_initialized = 1;
    pthread_mutex_unlock(&g_upg_mutex);

    /* 回调已移除（core 直接调用 do_verify/do_apply） */

    /* 启动 10 分钟回滚计数器定时器 */
    pthread_t tid;
    if (pthread_create(&tid, NULL, rollback_timer_thread, NULL) == 0) {
        pthread_detach(tid);
        printf("[Upgrade] Rollback timer thread started (10min)\n");
    } else {
        printf("[Upgrade] WARNING: failed to start rollback timer thread\n");
    }

    printf("[Upgrade] Module initialized\n");
    return XG_UPG_OK;
}

void xg1x2_upgrade_exit(void)
{
    pthread_mutex_lock(&g_upg_mutex);
    g_upg_initialized = 0;
    pthread_mutex_unlock(&g_upg_mutex);
    printf("[Upgrade] Module exited\n");
}

/* ============================================
 * 目录初始化
 * ============================================ */
static int ensure_dirs(void)
{
    mkdir(XG_UPG_BASE_DIR, 0755);
    mkdir(XG_UPG_PKG_DIR, 0755);
    mkdir(XG_UPG_TMP_DIR, 0755);
    return XG_OK;
}

/* ============================================
 * 从环境变量读取分区信息
 * ============================================ */
static int get_partition_from_env(char *active, char *standby, int len)
{
    char line[256];
    FILE *fp;

    if (active) active[0] = '\0';
    if (standby) standby[0] = '\0';

    /* 默认值 */
    if (active)  strncpy(active,  "rootfs_a", len > 8 ? 8 : len);
    if (standby) strncpy(standby, "rootfs_b", len > 8 ? 8 : len);

    /* 从 /proc/cmdline 解析 boot_partition= */
    fp = fopen("/proc/cmdline", "r");
    if (fp) {
        if (fgets(line, sizeof(line), fp)) {
            char *p = strstr(line, "boot_partition=");
            if (!p) p = strstr(line, "mtdroot=");
            if (p) {
                p = strchr(p, '=');
                if (p) {
                    p++;
                    char *end = p;
                    while (*end && *end != ' ' && *end != '\n') end++;
                    int plen = end - p;
                    if (active && plen > 0 && plen < len) {
                        strncpy(active, p, plen);
                        active[plen] = '\0';
                    }
                }
            }
        }
        fclose(fp);
    }

    /* 备用分区 = 当前分区取反 */
    if (standby && active) {
        if (strstr(active, "rootfs_a")) {
            strncpy(standby, "rootfs_b", len - 1);
        } else {
            strncpy(standby, "rootfs_a", len - 1);
        }
    }
    return XG_OK;
}

/* ============================================
 * 解析 URL，获取 host/path/user/pass
 * ============================================ */
static int parse_url(const char *url, char *proto, int proto_len,
                     char *host, int host_len,
                     char *port_str, int port_len,
                     char *path, int path_len,
                     char *user, int user_len,
                     char *pass, int pass_len)
{
    if (!url || !proto) return -1;

    const char *p = url;
    const char *slash;

    /* 协议 */
    const char *colon = strstr(p, "://");
    if (colon) {
        int plen = colon - p;
        if (plen >= proto_len) plen = proto_len - 1;
        strncpy(proto, p, plen);
        proto[plen] = '\0';
        p = colon + 3;
    } else {
        strncpy(proto, "file", proto_len - 1);
    }

    /* 用户名:密码@ */
    char *at = strchr(p, '@');
    if (at) {
        char *colon2 = strchr(p, ':');
        if (colon2 && colon2 < at) {
            int ulen = colon2 - p;
            int plen2 = at - (colon2 + 1);
            if (ulen >= user_len) ulen = user_len - 1;
            if (plen2 >= pass_len) plen2 = pass_len - 1;
            strncpy(user, p, ulen);
            user[ulen] = '\0';
            strncpy(pass, colon2 + 1, plen2);
            pass[plen2] = '\0';
        } else {
            int ulen = at - p;
            if (ulen >= user_len) ulen = user_len - 1;
            strncpy(user, p, ulen);
            user[ulen] = '\0';
        }
        p = at + 1;
    }

    /* host:port/path */
    slash = strchr(p, '/');
    char *colon3 = strchr(p, ':');

    if (slash && colon3 && colon3 > slash) {
        colon3 = NULL;
    }

    if (colon3) {
        int hlen = colon3 - p;
        if (hlen >= host_len) hlen = host_len - 1;
        strncpy(host, p, hlen);
        host[hlen] = '\0';
        p = colon3 + 1;
        if (slash) {
            int slen = slash - p;
            if (slen >= port_len) slen = port_len - 1;
            strncpy(port_str, p, slen);
            port_str[slen] = '\0';
        }
        if (slash) p = slash;
    } else {
        if (slash) {
            int hlen = slash - p;
            if (hlen >= host_len) hlen = host_len - 1;
            strncpy(host, p, hlen);
            host[hlen] = '\0';
            p = slash;
        } else {
            strncpy(host, p, host_len - 1);
        }
    }

    if (path_len > 0 && p) {
        strncpy(path, p, path_len - 1);
        path[path_len - 1] = '\0';
    }

    return 0;
}

/* ============================================
 * 执行 TFTP 下载
 * ============================================ */
static int do_tftp_download(const char *host, const char *remote_file,
                            const char *local_path)
{
    char cmd[512];
    int ret;

    printf("[Upgrade-TFTP] Downloading %s from %s -> %s\n",
           remote_file, host, local_path);

    /* 删除残留文件（上次下载失败遗留） */
    unlink(local_path);

    /* TFTP 下载：busybox tftp 格式 tftp -g -r <remote> -l <local> <server> */
    snprintf(cmd, sizeof(cmd),
             "tftp -g -r '%s' -l '%s' '%s'",
             remote_file, local_path, host);

    printf("[Upgrade-TFTP] CMD: %s\n", cmd);
    ret = run_cmd_with_timeout(cmd, 1200);  /* 20分钟，165MB大文件需要更长 */

    if (ret != 0) {
        printf("[Upgrade-TFTP] Download failed (exit=%d)\n", ret);
        if (ret == -1) {
            printf("[Upgrade-TFTP] Timeout (file may be large, try again)\n");
        }
        return XG_UPG_ERR_DOWNLOAD;
    }

    if (access(local_path, R_OK) != 0) {
        printf("[Upgrade-TFTP] File not found after download: %s\n", local_path);
        return XG_UPG_ERR_DOWNLOAD;
    }

    printf("[Upgrade-TFTP] Download complete: %s\n", local_path);
    return XG_UPG_OK;
}

/* ============================================
 * 执行 SCP 下载
 * ============================================ */
static int do_scp_download(const char *host, const char *remote_path,
                           const char *user, const char *pass,
                           const char *local_path)
{
    char cmd[640];
    int ret;

    printf("[Upgrade-SCP] Downloading %s@%s:%s -> %s\n",
           user, host, remote_path, local_path);

    /* 删除残留文件（上次下载失败遗留） */
    unlink(local_path);

    if (pass && pass[0]) {
        /* 有密码：使用 sshpass + scp */
        snprintf(cmd, sizeof(cmd),
                 "sshpass -p '%s' scp -o StrictHostKeyChecking=no "
                 "-o ConnectTimeout=60 -o BatchMode=no "
                 "'%s@%s:%s' '%s'",
                 pass, user, host, remote_path, local_path);
    } else {
        /* 无密码：使用 scp + 公钥（需要预置 /root/.ssh/id_rsa）*/
        snprintf(cmd, sizeof(cmd),
                 "scp -i /root/.ssh/id_rsa "
                 "-o PreferredAuthentications=publickey "
                 "-o StrictHostKeyChecking=no "
                 "-o ConnectTimeout=60 -o BatchMode=yes "
                 "'%s@%s:%s' '%s'",
                 user, host, remote_path, local_path);
    }

    printf("[Upgrade-SCP] CMD: scp ...\n");  /* 不打印密码 */
    ret = run_cmd_with_timeout(cmd, 1200);  /* 20分钟，165MB大文件需要更长 */

    if (ret != 0) {
        printf("[Upgrade-SCP] Download failed (exit=%d)\n", ret);
        if (ret == 1) return XG_UPG_ERR_AUTH;
        if (ret == -1) {
            printf("[Upgrade-SCP] Timeout (file may be large, try again)\n");
        }
        return XG_UPG_ERR_DOWNLOAD;
    }

    if (access(local_path, R_OK) != 0) {
        printf("[Upgrade-SCP] File not found after download: %s\n", local_path);
        return XG_UPG_ERR_DOWNLOAD;
    }

    printf("[Upgrade-SCP] Download complete: %s\n", local_path);
    return XG_UPG_OK;
}

/* ============================================
 * 下载主函数（我们实现）
 *
 * URL 格式：
 *   tftp://<host>/<remote_path>
 *   scp://[<user>[:<pass>]@]<host>:/<remote_path>
 * ============================================ */
static int do_download(const char *url, const char *local_name)
{
    char proto[16] = {0};
    char host[128] = {0};
    char port_str[16] = {0};
    char path[256] = {0};
    char user[64] = {0};
    char pass[64] = {0};
    char local_path[320];

    parse_url(url, proto, sizeof(proto),
              host, sizeof(host),
              port_str, sizeof(port_str),
              path, sizeof(path),
              user, sizeof(user),
              pass, sizeof(pass));

    printf("[Upgrade] Download: proto=%s host=%s path=%s user=%s\n",
           proto, host, path, user);

    if (!host[0] || !path[0]) {
        printf("[Upgrade] Invalid URL: %s\n", url);
        return XG_UPG_ERR_PARAM;
    }

    /* 构建本地文件路径：始终固定为 upgrade.bin */
    snprintf(local_path, sizeof(local_path), "%s/upgrade.bin", XG1X2_UPG_PKG_DIR);
    strncpy(g_last_local_name, "upgrade.bin", sizeof(g_last_local_name) - 1);

    /* 从 URL path 提取文件名（用于 scp 远程路径） */
    const char *remote_file = strrchr(path, '/');
    remote_file = remote_file ? remote_file + 1 : path;

    printf("[Upgrade] Local path: %s\n", local_path);

    int ret;
    if (strcmp(proto, "scp") == 0) {
        if (!user[0]) strncpy(user, "root", sizeof(user) - 1);
        ret = do_scp_download(host, path, user, pass, local_path);
    } else {
        /* 默认 TFTP */
        ret = do_tftp_download(host, path, local_path);
    }

    if (ret != XG_UPG_OK) return ret;

    update_progress(100);
    return XG_UPG_OK;
}

/* ============================================
 * 异步下载上下文
 * ============================================ */
static char             g_async_url[256]     = {0};
static char             g_async_localname[64] = {0};
static pthread_mutex_t  g_async_mutex = PTHREAD_MUTEX_INITIALIZER;

static void* download_async_thread(void *arg)
{
    (void)arg;
    pthread_mutex_lock(&g_async_mutex);
    char url[256], localname[64];
    strncpy(url, g_async_url, sizeof(url) - 1);
    strncpy(localname, g_async_localname, sizeof(localname) - 1);
    pthread_mutex_unlock(&g_async_mutex);

    printf("[Upgrade-Async] Starting download: url=%s local=%s\n", url, localname);
    int r = xg1x2_upgrade_download(url, localname[0] ? localname : NULL, NULL);
    printf("[Upgrade-Async] Download finished: ret=%d\n", r);
    return (void*)(intptr_t)r;
}

/**
 * @brief 异步下载（独立线程，立即返回）
 */
void xg1x2_upgrade_download_async(const char *url, const char *local_name)
{
    pthread_mutex_lock(&g_async_mutex);
    strncpy(g_async_url, url ? url : "", sizeof(g_async_url) - 1);
    strncpy(g_async_localname, local_name ? local_name : "", sizeof(g_async_localname) - 1);
    pthread_mutex_unlock(&g_async_mutex);

    pthread_t tid;
    if (pthread_create(&tid, NULL, download_async_thread, NULL) == 0) {
        pthread_detach(tid);
        printf("[Upgrade-Async] Thread started\n");
    } else {
        printf("[Upgrade-Async] pthread_create failed\n");
    }
}

/* ============================================
 * 下载接口（公开，同步版）
 * ============================================ */
int xg1x2_upgrade_download(const char *url, const char *local_name,
                           xg_upg_progress_cb cb)
{
    int ret;

    if (!url || !url[0]) {
        return XG_UPG_ERR_PARAM;
    }

    pthread_mutex_lock(&g_upg_mutex);
    /* 如果上次下载失败遗留，自动重置状态，允许重新下载 */
    if (g_upg_status.state == XG_UPG_STATE_FAILED) {
        g_upg_status.state = XG_UPG_STATE_IDLE;
        printf("[Upgrade] Previous download failed, resetting state to IDLE\n");
    }
    if (g_upg_status.state != XG_UPG_STATE_IDLE) {
        pthread_mutex_unlock(&g_upg_mutex);
        return XG_UPG_ERR_BUSY;
    }

    g_upg_cancelled = 0;
    g_progress_cb = cb;
    g_upg_status.state = XG_UPG_STATE_DOWNLOADING;
    g_upg_status.progress = 0;
    g_upg_status.error_code = 0;
    g_upg_status.last_error[0] = '\0';
    pthread_mutex_unlock(&g_upg_mutex);

    if (cb) cb(0);
    unlink(XG_UPG_PKG_DEFAULT);

    printf("[Upgrade] Downloading: %s\n", url);
    ret = do_download(url, local_name);

    pthread_mutex_lock(&g_upg_mutex);
    if (g_upg_cancelled) {
        g_upg_status.state = XG_UPG_STATE_IDLE;
        g_upg_status.progress = 0;
        pthread_mutex_unlock(&g_upg_mutex);
        if (cb) cb(0);
        return XG_UPG_ERR_CANCELLED;
    }

    if (ret != XG_UPG_OK) {
        g_upg_status.state = XG_UPG_STATE_FAILED;
        g_upg_status.error_code = XG_UPG_ERR_DOWNLOAD;
        snprintf(g_upg_status.last_error, sizeof(g_upg_status.last_error),
                 "Download failed: %s", xg1x2_upgrade_strerror(ret));
        pthread_mutex_unlock(&g_upg_mutex);
        if (cb) cb(0);
        return XG_UPG_ERR_DOWNLOAD;
    }

    g_upg_status.state = XG_UPG_STATE_IDLE;
    g_upg_status.progress = 100;
    pthread_mutex_unlock(&g_upg_mutex);

    if (cb) cb(100);
    printf("[Upgrade] Download complete: %s\n", url);
    return XG_UPG_OK;
}

/* ============================================
 * 验证接口（调用同事回调）
 * ============================================ */
int xg1x2_upgrade_verify(const char *pkg_path,
                         xg_upg_hash_type_t hash_type,
                         const char *expected)
{
    const char *path;
    int ret;

    pthread_mutex_lock(&g_upg_mutex);
    /* 允许从 FAILED 状态重试（下载失败后可重试验证）*/
    if (g_upg_status.state != XG_UPG_STATE_IDLE &&
        g_upg_status.state != XG_UPG_STATE_FAILED) {
        pthread_mutex_unlock(&g_upg_mutex);
        return XG_UPG_ERR_BUSY;
    }
    g_upg_status.state = XG_UPG_STATE_IDLE;
    pthread_mutex_unlock(&g_upg_mutex);

    if (pkg_path && pkg_path[0]) {
        /* 用户指定文件名：加上升级包目录前缀 */
        static char full_path[320];
        if (strchr(pkg_path, '/')) {
            snprintf(full_path, sizeof(full_path), "%s", pkg_path);
        } else {
            snprintf(full_path, sizeof(full_path), "%s/%s", XG_UPG_PKG_DIR, pkg_path);
        }
        path = full_path;
    } else if (g_last_local_name[0]) {
        /* 使用上次下载的文件名 */
        static char auto_path[320];
        snprintf(auto_path, sizeof(auto_path), "%s/%s",
                 XG_UPG_PKG_DIR, g_last_local_name);
        path = auto_path;
    } else {
        path = XG_UPG_PKG_DEFAULT;
    }
    pthread_mutex_unlock(&g_upg_mutex);

    printf("[Upgrade] Verifying: %s (type=%d, expected=%s)\n",
           path, hash_type, expected ? expected : "none");

    pthread_mutex_lock(&g_upg_mutex);
    g_upg_status.state = XG_UPG_STATE_VERIFYING;
    g_upg_status.progress = 0;
    pthread_mutex_unlock(&g_upg_mutex);
    update_progress(10);

    if (g_verify_fn) {
        /* 优先用同事实现的验证回调 */
        printf("[Upgrade] Using colleague verify callback\n");
        update_progress(50);
        ret = g_verify_fn(path, hash_type, expected);
    } else {
        /* 回调未注册，返回错误（实际上 init 中已注册，不应该走到这里）*/
        printf("[Upgrade] ERROR: verify callback not registered!\n");
        ret = XG_UPG_ERR_VERIFY;
    }

    if (ret == XG_UPG_OK) {
        update_progress(100);
        pthread_mutex_lock(&g_upg_mutex);
        g_upg_status.state = XG_UPG_STATE_IDLE;
        g_upg_status.progress = 100;
        pthread_mutex_unlock(&g_upg_mutex);
        printf("[Upgrade] Verify OK\n");
    } else {
        pthread_mutex_lock(&g_upg_mutex);
        g_upg_status.state = XG_UPG_STATE_FAILED;
        g_upg_status.error_code = XG_UPG_ERR_VERIFY;
        snprintf(g_upg_status.last_error, sizeof(g_upg_status.last_error),
                 "Verify failed: %s", xg1x2_verify_strerror(ret));
        pthread_mutex_unlock(&g_upg_mutex);
        printf("[Upgrade] Verify failed: %s\n", xg1x2_verify_strerror(ret));
    }

    return ret;
}

/* ============================================
 * 执行升级接口（调用同事回调）
 * ============================================ */
int xg1x2_upgrade_apply(const char *pkg_path)
{
    const char *path;
    int ret;

    pthread_mutex_lock(&g_upg_mutex);
    /* 允许从 FAILED 状态重试 */
    if (g_upg_status.state != XG_UPG_STATE_IDLE &&
        g_upg_status.state != XG_UPG_STATE_FAILED) {
        pthread_mutex_unlock(&g_upg_mutex);
        return XG_UPG_ERR_BUSY;
    }
    g_upg_status.state = XG_UPG_STATE_IDLE;
    pthread_mutex_unlock(&g_upg_mutex);

    if (pkg_path && pkg_path[0]) {
        /* 用户指定文件名：加上升级包目录前缀 */
        static char full_path[320];
        if (strchr(pkg_path, '/')) {
            snprintf(full_path, sizeof(full_path), "%s", pkg_path);
        } else {
            snprintf(full_path, sizeof(full_path), "%s/%s", XG_UPG_PKG_DIR, pkg_path);
        }
        path = full_path;
    } else if (g_last_local_name[0]) {
        static char auto_path[320];
        snprintf(auto_path, sizeof(auto_path), "%s/%s",
                 XG_UPG_PKG_DIR, g_last_local_name);
        path = auto_path;
    } else {
        path = XG_UPG_PKG_DEFAULT;
    }

    printf("[Upgrade] Applying: %s\n", path);

    pthread_mutex_lock(&g_upg_mutex);
    g_upg_status.state = XG_UPG_STATE_APPLYING;
    g_upg_status.progress = 0;
    pthread_mutex_unlock(&g_upg_mutex);
    update_progress(10);

    if (g_apply_fn) {
        /* 优先用同事实现的升级回调 */
        printf("[Upgrade] Using colleague apply callback\n");
        update_progress(50);
        ret = g_apply_fn(path);
    } else {
        /* 回调未注册，返回错误（实际上 init 中已注册，不应该走到这里）*/
        printf("[Upgrade] ERROR: apply callback not registered!\n");
        ret = XG_UPG_ERR_APPLY;
    }

    if (ret == XG_UPG_OK) {
        update_progress(100);
        pthread_mutex_lock(&g_upg_mutex);
        g_upg_status.state = XG_UPG_STATE_REBOOTING;
        g_upg_status.progress = 100;
        pthread_mutex_unlock(&g_upg_mutex);
        printf("[Upgrade] Apply OK. Ready to reboot.\n");
    } else {
        pthread_mutex_lock(&g_upg_mutex);
        g_upg_status.state = XG_UPG_STATE_FAILED;
        g_upg_status.error_code = XG_UPG_ERR_APPLY;
        snprintf(g_upg_status.last_error, sizeof(g_upg_status.last_error),
                 "Apply failed: %s", xg1x2_upgrade_strerror(ret));
        pthread_mutex_unlock(&g_upg_mutex);
        printf("[Upgrade] Apply failed: %s\n", xg1x2_upgrade_strerror(ret));
    }

    return ret;
}

/* ============================================
 * 状态查询
 * ============================================ */
int xg1x2_upgrade_status(xg_upgrade_status_t *status)
{
    if (!status) return XG_UPG_ERR_PARAM;
    pthread_mutex_lock(&g_upg_mutex);
    memcpy(status, &g_upg_status, sizeof(xg_upgrade_status_t));
    pthread_mutex_unlock(&g_upg_mutex);
    return XG_UPG_OK;
}

/* ============================================
 * 包信息查询
 * ============================================ */
int xg1x2_upgrade_get_pkg_info(xg_upgrade_pkg_info_t *info)
{
    if (!info) return XG_UPG_ERR_PARAM;
    pthread_mutex_lock(&g_upg_mutex);
    if (g_upg_status.pkg_info.version[0] == '\0') {
        pthread_mutex_unlock(&g_upg_mutex);
        return XG_UPG_ERR_NO_PACKAGE;
    }
    memcpy(info, &g_upg_status.pkg_info, sizeof(xg_upgrade_pkg_info_t));
    pthread_mutex_unlock(&g_upg_mutex);
    return XG_UPG_OK;
}

/* ============================================
 * 取消操作
 * ============================================ */
int xg1x2_upgrade_cancel(void)
{
    pthread_mutex_lock(&g_upg_mutex);
    if (g_upg_status.state == XG_UPG_STATE_DOWNLOADING) {
        g_upg_cancelled = 1;
        pthread_mutex_unlock(&g_upg_mutex);
        printf("[Upgrade] Cancel requested\n");
        return XG_UPG_OK;
    }
    pthread_mutex_unlock(&g_upg_mutex);
    return XG_UPG_ERR;
}

/* ============================================
 * 分区操作（供同事调用）
 * ============================================ */

int xg1x2_upgrade_get_partitions(char *active, char *standby, int len)
{
    return get_partition_from_env(active, standby, len);
}

/* ============================================
 * 重启接口（我们实现）
 * ============================================ */
/* ============================================
 * UBoot 环境变量读写（通过 fw_printenv / fw_setenv）
 * ============================================ */
static int write_uboot_env(const char *key, const char *value)
{
    char cmd[384];
    snprintf(cmd, sizeof(cmd),
             "fw_setenv %s %s 2>&1", key, value);

    printf("[Upgrade-Env] Setting: %s=%s\n", key, value);
    int ret = system(cmd);
    if (ret != 0) {
        printf("[Upgrade-Env] WARNING: fw_setenv failed (ret=%d). "
               "Check if UBoot env is writable.\n", ret);
    }
    return (ret == 0) ? XG_UPG_OK : XG_UPG_ERR;
}

static int read_uboot_env(const char *key, char *buf, int buflen)
{
    if (!key || !buf || buflen <= 0) return XG_UPG_ERR_PARAM;
    buf[0] = '\0';

    char cmd[256];
    snprintf(cmd, sizeof(cmd), "fw_printenv %s 2>/dev/null", key);

    FILE *fp = popen(cmd, "r");
    if (!fp) return XG_UPG_ERR;
    char line[256] = {0};
    char *out = fgets(line, sizeof(line), fp);
    int ret = XG_UPG_ERR;
    if (out) {
        char *eq = strchr(line, '=');
        if (eq) {
            int len = strlen(eq + 1);
            while (len > 0 && (eq[len] == '\n' || eq[len] == '\r')) len--;
            int copylen = (len < buflen - 1) ? len : buflen - 1;
            strncpy(buf, eq + 1, copylen);
            buf[copylen] = '\0';
            ret = XG_UPG_OK;
        }
    }
    pclose(fp);
    return ret;
}

/* ============================================
 * 升级包格式检测
 * 返回值: 1=目录, 0=单个文件, -1=不存在
 * ============================================ */

/* ============================================
 * 计算文件哈希（内部验证实现）
 * hash_type: 1=MD5, 2=SHA256
 * ============================================ */

/* ============================================
 * 回滚计数器检查（由 10 分钟定时器线程调用）
 *
 * 逻辑：
 * - Core 启动时启动一个 10 分钟定时器
 * - 10 分钟后检查 boot_rf_count 和 boot_kl_count
 * - 如果 > 0，说明上次升级后运行正常，清零计数器
 * - 如果均为 0，说明正常启动（无升级或已确认）
 * ============================================ */
static int check_rollback_count(void)
{
    char buf[32] = {0};

    /* 读取 boot_rf_count */
    int rf_count = -1;
    if (read_uboot_env("boot_rf_count", buf, sizeof(buf)) == XG_UPG_OK) {
        rf_count = atoi(buf);
    }

    /* 读取 boot_kl_count */
    memset(buf, 0, sizeof(buf));
    int kl_count = -1;
    if (read_uboot_env("boot_kl_count", buf, sizeof(buf)) == XG_UPG_OK) {
        kl_count = atoi(buf);
    }

    printf("[Upgrade-Timer] boot_rf_count=%d, boot_kl_count=%d\n", rf_count, kl_count);

    if (rf_count > 0 || kl_count > 0) {
        printf("[Upgrade-Timer] System stable after upgrade. Clearing rollback counters.\n");
        if (rf_count > 0) write_uboot_env("boot_rf_count", "0");
        if (kl_count > 0) write_uboot_env("boot_kl_count", "0");
        xg_log(XG_LOG_INFO, LOG_SOURCE_SYSTEM,
                "Upgrade confirmed SUCCESS: boot_rf_count=%d, boot_kl_count=%d -> cleared",
                rf_count, kl_count);
    } else {
        printf("[Upgrade-Timer] No pending rollback counters.\n");
    }

    return XG_UPG_OK;
}

static void* rollback_timer_thread(void *arg)
{
    (void)arg;
    printf("[Upgrade-Timer] Waiting 10 minutes before checking rollback counters...\n");
    sleep(10 * 60);  /* 10 分钟 */
    printf("[Upgrade-Timer] 10 minutes elapsed. Checking rollback counters.\n");
    check_rollback_count();
    return NULL;
}

int xg1x2_upgrade_reboot(void)
{
    printf("[Upgrade] Rebooting system...\n");
    xg_log(XG_LOG_WARN, LOG_SOURCE_SYSTEM, "System rebooting for upgrade");
    sleep(2);
    sync();
#if defined(__linux__)
    reboot(LINUX_REBOOT_CMD_RESTART);
#else
    system("reboot");
#endif
    return XG_UPG_OK;  /* 不会返回 */
}
