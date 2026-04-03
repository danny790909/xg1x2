/**
 * @file xg1x2_core.c
 * @brief 核心服务主程序 - 光开关设备的核心进程
 */

#define _POSIX_C_SOURCE 199309L
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/stat.h>
#include <signal.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/select.h>
#include <pthread.h>
#include <fcntl.h>
#include <time.h>
#include <arpa/inet.h>

#include "../inc/xg1x2_core.h"
#include "../inc/xg1x2_config.h"
#include "../inc/xg1x2_common.h"
#include "../inc/xg1x2_vlan.h"
#include "../inc/xg1x2_ntp.h"
#include "../inc/xg1x2_biz.h"
#include "../../driver/inc/xg1x2_gpio.h"
#include "../../lib/xg1x2_uds.h"
#include "../../log/inc/xg1x2_log.h"
#include "../../upgrade/inc/xg1x2_upgrade.h"
#include "../inc/upgrade.h"

#define DOWNLOAD_UPGRADE_FILE_PATH "/mnt/UDISK/xg1x2/upgrade/pkg/upgrade.bin"

/* 全局状态 */
static volatile int g_running = 1;
static xg_uds_server_t *g_uds_server = NULL;
static pthread_mutex_t g_core_mutex = PTHREAD_MUTEX_INITIALIZER;
static int g_trap_fifo_fd = -1;

/* 呼吸灯线程控制 */
static pthread_t g_breathing_thread;
static volatile int g_breathing_enabled = 0;

/* 光电开关监控线程 */
static pthread_t g_switch_monitor_thread;
static volatile int g_switch_monitor_running = 0;
static xg_switch_state_t g_last_switch_state = {
    .port = XG_SWITCH_PORT_UNKNOWN,
    .status = XG_SWITCH_OK,
    .pd0_val = -1,
    .pd1_val = -1,
    .pd21_val = -1,
    .pd22_val = -1,
    .pd20_val = 0,
    .last_switch_time = 0,
    .switch_count = 0,
};

/* 信号处理 */
static void signal_handler(int signo)
{
    printf("\n[Core] Received signal %d, shutting down...\n", signo);
    g_running = 0;
}

/**
 * @brief 初始化信号处理
 */
void xg_core_signal_init(void)
{
    struct sigaction sa;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    sigaction(SIGINT,  &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGSEGV, &sa, NULL);
}

/**
 * @brief 呼吸灯线程
 * 使用正弦函数模拟呼吸灯效果，周期2秒
 */
static void* breathing_thread(void *arg)
{
    (void)arg;
    struct timespec ts;
    float phase = 0.0f;
    const float freq = 0.5f; /* 0.5Hz, 周期2秒 */
    const int duty_cycle = 500; /* 半周期500ms */

    printf("[Core] Breathing LED thread started\n");

    while (g_running && g_breathing_enabled) {
#if XG_ARCH_ARM
        /* ARM真实硬件：使用PWM或GPIO翻转模拟呼吸灯 */
        static int led_on = 0;
        /* 简化实现：在占空比窗口内亮灯 */
        /* 精确实现需要timerfd，此处做近似模拟 */
        clock_gettime(CLOCK_MONOTONIC, &ts);
        float t = ts.tv_sec + ts.tv_nsec / 1e9f;
        float sine = (sinf(2 * 3.14159f * freq * t) + 1.0f) / 2.0f; /* 0~1 */
        int on = (sine > 0.5f) ? 1 : 0;

        if (on != led_on) {
            led_on = on;
            xg_gpio_power_led_set(led_on ? XG_GPIO_LED_ON : XG_GPIO_LED_OFF);
        }
#endif
#if XG_ARCH_X86
        /* 无操作 */
#endif
        usleep(50000); /* 50ms采样间隔 */
    }

    printf("[Core] Breathing LED thread stopped\n");
    return NULL;
}

/**
 * @brief 启动呼吸灯线程
 */
static int start_breathing_led(void)
{
    if (g_breathing_enabled) {
        return XG_OK;
    }

    g_breathing_enabled = 1;

    int ret = pthread_create(&g_breathing_thread, NULL, breathing_thread, NULL);
    if (ret != 0) {
        printf("[Core] Failed to create breathing thread: %s\n", strerror(ret));
        g_breathing_enabled = 0;
        return XG_ERR;
    }

    pthread_detach(g_breathing_thread);
    return XG_OK;
}

/**
 * @brief 停止呼吸灯线程
 */
static void stop_breathing_led(void)
{
    g_breathing_enabled = 0;
}

/* 前向声明：Trap FIFO 通知（定义在后面）*/
static void trap_fifo_notify(const char *fmt, ...);

/* ============================================
 * 光电开关监控线程
 * 每 500ms 读取一次输入引脚状态，
 * 检测光路切换和异常，并更新 LED
 * ============================================ */
static void* switch_monitor_thread(void *arg)
{
    (void)arg;
    xg_switch_state_t cur;
    time_t last_log_time = 0;

    printf("[Core] Switch monitor thread started\n");

    while (g_running && g_switch_monitor_running) {

#if XG_ARCH_ARM
        /* 读取当前光路状态（同时更新 PD21/PD22 LED）*/
        if (xg_gpio_switch_read(&cur) != XG_OK) {
            usleep(500000);
            continue;
        }
#elif XG_ARCH_X86
        if (xg_gpio_switch_read(&cur) != XG_OK) {
            usleep(500000);
            continue;
        }
#endif

        /* 判断是否有变化 */
        int changed = 0;
        int became_normal = 0;
        int became_err = 0;
        int switch_changed = 0;

        if (g_last_switch_state.pd0_val != cur.pd0_val ||
            g_last_switch_state.pd1_val != cur.pd1_val) {
            changed = 1;
            if (g_last_switch_state.status == XG_SWITCH_ERR && cur.status == XG_SWITCH_OK) {
                became_normal = 1;
            }
            if (g_last_switch_state.status == XG_SWITCH_OK && cur.status == XG_SWITCH_ERR) {
                became_err = 1;
            }
            if (g_last_switch_state.port != cur.port && cur.status == XG_SWITCH_OK) {
                switch_changed = 1;
            }
        }

        if (changed) {
            /* 写日志（限速：每秒最多一次）*/
            time_t now = time(NULL);
            if (now - last_log_time >= 1) {
                last_log_time = now;

                if (became_err) {
                    xg_log(XG_LOG_WARN, LOG_SOURCE_SWITCH,
                            "Optical switch ERROR: PD0=%d PD1=%d (both high or both low)",
                            cur.pd0_val, cur.pd1_val);
                    /* 发送 Trap */
                    trap_fifo_notify("switch:error");
                } else if (became_normal) {
                    xg_log(XG_LOG_INFO, LOG_SOURCE_SWITCH,
                            "Optical switch recovered to port %d",
                            (int)cur.port);
                    trap_fifo_notify("switch:normal");
                } else if (switch_changed) {
                    xg_log(XG_LOG_INFO, LOG_SOURCE_SWITCH,
                            "Optical switch detected: port %d", (int)cur.port);
                    trap_fifo_notify("switch:%d", (int)cur.port);
                }
            }
        }

        g_last_switch_state = cur;
        usleep(500000); /* 500ms 轮询 */
    }

    printf("[Core] Switch monitor thread stopped\n");
    return NULL;
}

/**
 * @brief 启动光电开关监控线程
 */
static int start_switch_monitor(void)
{
    if (g_switch_monitor_running) return XG_OK;

    g_switch_monitor_running = 1;
    int ret = pthread_create(&g_switch_monitor_thread, NULL,
                             switch_monitor_thread, NULL);
    if (ret != 0) {
        printf("[Core] Failed to create switch monitor thread: %s\n",
               strerror(ret));
        g_switch_monitor_running = 0;
        return XG_ERR;
    }
    pthread_detach(g_switch_monitor_thread);
    return XG_OK;
}

/**
 * @brief 停止光电开关监控线程
 */
static void stop_switch_monitor(void)
{
    g_switch_monitor_running = 0;
}

/**
 * @brief 向 Trap FIFO 写入事件（通知 Python Bridge 发送 Trap）
 * @param fmt 事件格式，如 "switch:%d"
 * @param ... 参数
 */
static void trap_fifo_notify(const char *fmt, ...)
{
    if (g_trap_fifo_fd < 0) {
        /* 尝试重新打开 FIFO */
        g_trap_fifo_fd = open(XG_SWITCH_FIFO, O_WRONLY | O_NONBLOCK);
        if (g_trap_fifo_fd < 0) {
            return;
        }
    }

    char msg[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(msg, sizeof(msg), fmt, args);
    va_end(args);

    ssize_t written = write(g_trap_fifo_fd, msg, strlen(msg));
    (void)written;
    printf("[Core] Trap event: %s\n", msg);
}

/* ============================================
 * 命令处理（核心业务逻辑）
 * ============================================ */

/**
 * @brief 处理客户端命令
 * @param cmd 命令ID（uint16_t）
 */
int xg_core_handle_cmd(uint16_t cmd, const void *in_data, uint32_t in_len,
                       void *out_data, uint32_t *out_len)
{
    int ret = XG_OK;
    char tmp[256] = {0};

    switch (cmd) {
        case XG_CMD_SWITCH_SET: {
            /* 光路切换: data = 4字节 int (网络序/big-endian) */
            int port;
            if (in_len == 0) {
                port = 1;
            } else if (in_len == 1) {
                port = (int)((const uint8_t*)in_data)[0];
            } else {
                /* 按4字节 int 解析（网络序） */
                uint32_t v = ((uint32_t)((const uint8_t*)in_data)[0] << 24) |
                             ((uint32_t)((const uint8_t*)in_data)[1] << 16) |
                             ((uint32_t)((const uint8_t*)in_data)[2] << 8) |
                             ((uint32_t)((const uint8_t*)in_data)[3]);
                port = (int)ntohl(v);
            }

            if (port < 1 || port > 2) {
                ret = XG_ERR_INVALID_PARAM;
                break;
            }

            ret = xg_biz_switch_set(port);
            if (ret == XG_OK) {
                snprintf(tmp, sizeof(tmp), "Switched to port %d", port);
                /* 通知 Trap 发送者（Python Bridge）光路已切换 */
                trap_fifo_notify("switch:%d", port);
            } else {
                snprintf(tmp, sizeof(tmp), "Switch failed: %d", ret);
            }
            break;
        }

        case XG_CMD_SWITCH_GET: {
            /* 获取当前光路 - 返回4字节 int (网络序/big-endian) */
            int port = xg_biz_switch_get();
            printf("[Core] SWITCH_GET: port=%d\n", port);
            if (out_data && out_len && *out_len >= sizeof(int)) {
                uint32_t v = htonl((uint32_t)port);
                ((uint8_t*)out_data)[0] = (uint8_t)((v >> 24) & 0xFF);
                ((uint8_t*)out_data)[1] = (uint8_t)((v >> 16) & 0xFF);
                ((uint8_t*)out_data)[2] = (uint8_t)((v >> 8) & 0xFF);
                ((uint8_t*)out_data)[3] = (uint8_t)(v & 0xFF);
                *out_len = sizeof(int);
                return XG_OK;
            }
            snprintf(tmp, sizeof(tmp), "Current port: %d", port);
            break;
        }

        case XG_CMD_SWITCH_STATUS: {
            /* 获取完整光电开关状态（包含PD输入/LED输出/异常状态）*/
            xg_switch_state_t st;
            memset(&st, 0, sizeof(st));
#if XG_ARCH_ARM
            int r = xg_gpio_switch_read(&st);
#else
            int r = xg_gpio_switch_read(&st);
#endif
            if (r == XG_OK && out_data && out_len) {
                int copylen = (int)sizeof(st) < *out_len ? (int)sizeof(st) : *out_len;
                memcpy(out_data, &st, copylen);
                *out_len = copylen;
                return XG_OK;
            }
            break;
        }

        case XG_CMD_VLAN_GET: {
            char buf[sizeof(xg_vlan_config_t)];
            int r = xg_biz_vlan_get(buf, sizeof(buf));
            if (r == XG_OK && out_data && out_len && *out_len >= sizeof(xg_vlan_config_t)) {
                memcpy(out_data, buf, sizeof(xg_vlan_config_t));
                *out_len = sizeof(xg_vlan_config_t);
                return XG_OK;
            }
            snprintf(tmp, sizeof(tmp), "VLAN get failed");
            break;
        }

        case XG_CMD_VLAN_SET: {
            ret = xg_biz_vlan_set(in_data, (int)in_len);
            snprintf(tmp, sizeof(tmp), ret == XG_OK ? "VLAN updated" : "VLAN update failed");
            break;
        }

        case XG_CMD_DEV_INFO: {
            xg_device_info_t info;
            xg_biz_get_dev_info(&info);
            if (out_data && out_len && *out_len >= sizeof(info)) {
                memcpy(out_data, &info, sizeof(info));
                *out_len = sizeof(info);
                return XG_OK;
            }
            snprintf(tmp, sizeof(tmp), "Model: %s, SW: %s", info.model, info.sw_version);
            break;
        }

        case XG_CMD_SYS_STATUS: {
            xg_sys_status_t status;
            xg_biz_get_sys_status(&status);
            if (out_data && out_len && *out_len >= sizeof(status)) {
                memcpy(out_data, &status, sizeof(status));
                *out_len = sizeof(status);
                return XG_OK;
            }
            snprintf(tmp, sizeof(tmp), "CPU: %.1f%%, Mem: %.1f%%",
                    status.cpu_usage, status.mem_usage);
            break;
        }

        case XG_CMD_CONFIG_GET: {
            if (in_data && in_len > 0) {
                char key[64] = {0};
                char value[128] = {0};
                int klen = in_len < 63 ? in_len : 63;
                memcpy(key, in_data, klen);
                key[klen] = '\0';
                ret = xg_biz_config_get(key, value, sizeof(value));
                if (ret == XG_OK && out_data && out_len) {
                    strncpy(out_data, value, *out_len - 1);
                    ((char*)out_data)[*out_len - 1] = '\0';
                    *out_len = strlen(out_data) + 1;
                    return XG_OK;
                }
            }
            ret = XG_ERR_NOT_FOUND;
            break;
        }

        case XG_CMD_CONFIG_SET: {
            if (in_data && in_len > 0) {
                const char *p = in_data;
                char key[64] = {0}, value[128] = {0};
                int i = 0;
                while (i < in_len && p[i] != '\0' && i < 63) {
                    key[i] = p[i];
                    i++;
                }
                if (i < (int)in_len) {
                    int j = 0;
                    while (i + j + 1 < (int)in_len && j < 127) {
                        value[j] = p[i + j + 1];
                        j++;
                    }
                }
                ret = xg_biz_config_set(key, value);
                if (ret == XG_OK) {
                    snprintf(tmp, sizeof(tmp), "Configuration changed. Use 'save memory' to persist.");
                }
            } else {
                ret = XG_ERR_INVALID_PARAM;
            }
            break;
        }

        case XG_CMD_CONFIG_SAVE: {
            ret = xg_config_save();
            /* 同时保存 VLAN 配置（内存→vlan.json，并应用到系统）*/
            if (xg_vlan_save() != XG_OK) {
                xg_log(XG_LOG_ERROR, LOG_SOURCE_CONFIG, "VLAN config save failed");
            }
            snprintf(tmp, sizeof(tmp), ret == XG_OK ? "Config saved" : "Save failed");
            break;
        }

        case XG_CMD_CONFIG_RESET: {
            xg_log(XG_LOG_WARN, LOG_SOURCE_CONFIG, "Factory reset initiated");
            ret = xg_biz_restore();
            snprintf(tmp, sizeof(tmp), "Factory reset");
            break;
        }

        case XG_CMD_SYS_REBOOT: {
            ret = xg_biz_reboot();
            snprintf(tmp, sizeof(tmp), "Rebooting...");
            break;
        }

        case XG_CMD_LOG_GET: {
            int page = 1;
            if (in_len >= 4) {
                page = ((int)((const uint8_t*)in_data)[0] << 24) |
                       ((int)((const uint8_t*)in_data)[1] << 16) |
                       ((int)((const uint8_t*)in_data)[2] << 8) |
                       ((int)((const uint8_t*)in_data)[3]);
            }
            if (page < 1) page = 1;
            if (page > 120) page = 120;

            printf("[Core] LOG_GET: page=%d\n", page);
            ret = xg_biz_get_log(out_data, out_len ? *out_len : 8192, page);
            if (ret == XG_OK && out_len) {
                *out_len = strlen(out_data) + 1;
                return XG_OK;
            }
            snprintf(tmp, sizeof(tmp), "No logs available");
            break;
        }

        case XG_CMD_PASSWORD_CHECK: {
            /* 密码验证请求: data=明文密码字符串 */
            if (in_data && in_len > 0) {
                char input_pwd[64] = {0};
                int plen = in_len < sizeof(input_pwd) - 1 ? in_len : sizeof(input_pwd) - 1;
                memcpy(input_pwd, in_data, plen);
                input_pwd[plen] = '\0';

                ret = xg_config_check_password(input_pwd);
                if (ret == XG_OK) {
                    snprintf(tmp, sizeof(tmp), "Password OK");
                } else {
                    snprintf(tmp, sizeof(tmp), "Password failed");
                }
            } else {
                ret = XG_ERR_INVALID_PARAM;
            }
            break;
        }

        /* ---- 用户管理命令 ---- */
        case XG_CMD_USER_LOGIN: {
            /* data = "username\0password\0" */
            char username[64] = {0};
            char password[64] = {0};
            if (in_data && in_len > 0) {
                int pos = 0;
                int i = 0;
                while (pos < (int)in_len && i < 63 && ((const char*)in_data)[pos] != '\0') {
                    username[i++] = ((const char*)in_data)[pos++];
                }
                username[i] = '\0';
                pos++; i = 0;
                while (pos < (int)in_len && i < 63 && ((const char*)in_data)[pos] != '\0') {
                    password[i++] = ((const char*)in_data)[pos++];
                }
                password[i] = '\0';
            }
            int priv = xg_config_check_user(username, password);
            if (priv >= 0) {
                snprintf(tmp, sizeof(tmp), "LOGIN_OK:%d:%s", priv, username);
                printf("[Core] USER_LOGIN: user=%s priv=%d OK\n", username, priv);
            } else {
                snprintf(tmp, sizeof(tmp), "LOGIN_FAILED");
                printf("[Core] USER_LOGIN: user=%s FAILED\n", username);
            }
            ret = (priv >= 0) ? XG_OK : XG_ERR_AUTH_FAILED;
            break;
        }

        case XG_CMD_USER_ADD: {
            /* data = "username\0password\0privilege(1byte)\0" */
            char username[64] = {0};
            char password[64] = {0};
            int privilege = 5;
            if (in_data && in_len > 0) {
                int pos = 0;
                int i = 0;
                while (pos < (int)in_len && i < 63 && ((const char*)in_data)[pos] != '\0') {
                    username[i++] = ((const char*)in_data)[pos++];
                }
                username[i] = '\0';
                pos++; i = 0;
                while (pos < (int)in_len && i < 63 && ((const char*)in_data)[pos] != '\0') {
                    password[i++] = ((const char*)in_data)[pos++];
                }
                password[i] = '\0';
                pos++; i = 0;
                if (pos < (int)in_len) {
                    privilege = ((const uint8_t*)in_data)[pos];
                }
            }
            printf("[Core] USER_ADD: user=%s priv=%d\n", username, privilege);
            int r = xg_config_add_user(username, password, privilege);
            snprintf(tmp, sizeof(tmp), r == 0 ? "User added" : "Failed");
            ret = r;
            break;
        }

        case XG_CMD_USER_DEL: {
            /* data = "username\0" */
            char username[64] = {0};
            if (in_data && in_len > 0) {
                int i = 0;
                while (i < 63 && i < (int)in_len && ((const char*)in_data)[i] != '\0') {
                    username[i] = ((const char*)in_data)[i];
                    i++;
                }
                username[i] = '\0';
            }
            printf("[Core] USER_DEL: user=%s\n", username);
            int r = xg_config_del_user(username);
            snprintf(tmp, sizeof(tmp), r == 0 ? "User deleted" : "User not found");
            ret = r;
            break;
        }

        case XG_CMD_USER_LIST: {
            xg_user_t users[XG_MAX_USERS];
            int n = xg_config_list_users(users, XG_MAX_USERS);
            if (n > 0 && out_data && out_len && *out_len >= n * (int)sizeof(xg_user_t)) {
                memcpy(out_data, users, n * sizeof(xg_user_t));
                *out_len = n * sizeof(xg_user_t);
                return XG_OK;
            }
            /* 失败时：返回0长度，CLI不会解析 */
            if (out_len) *out_len = 0;
            ret = XG_ERR;
            break;
        }

        case XG_CMD_NTP_SYNC: {
            ret = xg_biz_ntp_sync();
            snprintf(tmp, sizeof(tmp), ret == XG_OK ? "NTP sync triggered" : "NTP sync failed");
            break;
        }

        case XG_CMD_USER_RESET: {
            if (!in_data || in_len == 0) {
                snprintf(tmp, sizeof(tmp), "Usage: reset user <username>");
                ret = XG_ERR_INVALID_PARAM;
                break;
            }
            char uname[64] = {0};
            int ul = in_len < (int)sizeof(uname) ? in_len : (int)sizeof(uname) - 1;
            memcpy(uname, in_data, ul);
            if (xg_config_reset_user(uname) == 0) {
                snprintf(tmp, sizeof(tmp), "User %s password reset to username", uname);
                ret = XG_OK;
            } else {
                snprintf(tmp, sizeof(tmp), "User %s not found", uname);
                ret = XG_ERR_NOT_FOUND;
            }
            break;
        }

        case XG_CMD_NTP_SET_SERVER: {
            if (in_data && in_len > 0 && in_len < (int)sizeof(tmp)) {
                char _server[64] = {0};
                memcpy(_server, in_data, in_len);
                xg_ntp_set_server(_server);
                snprintf(tmp, sizeof(tmp), "NTP server set to %s", _server);
                ret = XG_OK;
            } else {
                ret = XG_ERR_INVALID_PARAM;
            }
            break;
        }

        case XG_CMD_NTP_SET_INTERVAL: {
            if (in_data && in_len >= (int)sizeof(int)) {
                int interval = *(int*)in_data;
                if (interval <= 0) interval = 600;
                /* 同时更新配置并持久化 */
                xg_device_config_t *cfg = xg_config_get();
                if (cfg) {
                    pthread_mutex_lock(&g_config_mutex);
                    cfg->ntp_interval = interval;
                    pthread_mutex_unlock(&g_config_mutex);
                }
                xg_config_save();
                xg_ntp_set_interval(interval);
                ret = XG_OK;
            } else {
                ret = XG_ERR_INVALID_PARAM;
            }
            break;
        }

        case XG_CMD_NTP_ENABLE: {
            int enable = 1;
            if (in_data && in_len >= (int)sizeof(int)) {
                enable = *(int*)in_data;
            }
            xg_ntp_enable(enable);
            snprintf(tmp, sizeof(tmp), enable ? "NTP enabled" : "NTP disabled");
            ret = XG_OK;
            break;
        }

        case XG_CMD_NTP_SET_TIMEZONE: {
            if (in_data && in_len > 0) {
                static char _tz[32] = {0};
                int len = in_len < sizeof(_tz) - 1 ? in_len : sizeof(_tz) - 1;
                memcpy(_tz, in_data, len);
                _tz[len] = '\0';
                xg_ntp_set_timezone(_tz);
                xg_config_set_timezone(_tz);
                snprintf(tmp, sizeof(tmp), "Timezone set to %s", _tz);
                ret = XG_OK;
            } else {
                ret = XG_ERR_INVALID_PARAM;
            }
            break;
        }

        case XG_CMD_NTP_GET_INFO: {
            xg_ntp_info_t info;
            xg_biz_ntp_get_info(&info);
            if (out_data && out_len && *out_len >= sizeof(info)) {
                memcpy(out_data, &info, sizeof(info));
                *out_len = sizeof(info);
                return XG_OK;
            }
            snprintf(tmp, sizeof(tmp), "NTP info unavailable");
            break;
        }

        /* ---- Syslog 命令 ---- */
        case XG_CMD_SYSLOG_GET: /* 8007 */
        case XG_CMD_SYSLOG_SET: { /* 8008 - 必须和 GET在同一 case块内 */
            if (cmd == XG_CMD_SYSLOG_SET) {
                if (!in_data || in_len <= 0) return XG_ERR;
                char data[128] = {0};
                int copy_len = in_len < (int)sizeof(data)-1 ? in_len : (int)sizeof(data)-1;
                memcpy(data, in_data, copy_len); data[copy_len] = '\0';
                char *sep = strchr(data, '|');
                if (!sep) return XG_ERR;
                *sep = '\0';
                int idx = atoi(data);
                char *addr_port = sep + 1;
                char *colon = strchr(addr_port, ':');
                int port = 514;
                if (colon) { *colon = '\0'; port = atoi(colon+1); }
                if (idx < 0 || idx >= 3) return XG_ERR;
                pthread_mutex_lock(&g_config_mutex);
                if (addr_port[0]) {
                    snprintf(g_config.syslog_addr[idx], sizeof(g_config.syslog_addr[idx]),
                             "%s:%d", addr_port, port);
                } else { g_config.syslog_addr[idx][0] = '\0'; }
                pthread_mutex_unlock(&g_config_mutex);
                return XG_OK;
            }
            /* GET: 返回 addr:port|addr:port|addr:port */
            char buf[512] = {0};
            char *p = buf;
            int left = sizeof(buf);
            pthread_mutex_lock(&g_config_mutex);
            for (int i = 0; i < 3; i++) {
                if (g_config.syslog_addr[i][0]) {
                    int n = snprintf(p, left, "%s", g_config.syslog_addr[i]);
                    if (n < 0 || n >= left) break;
                    p += n; left -= n;
                }
                if (i < 2 && left > 0) { *p++ = '|'; left--; }
            }
            pthread_mutex_unlock(&g_config_mutex);
            if (out_data && out_len && *out_len > 0) {
                int copy = strlen(buf) < *out_len ? strlen(buf) : *out_len;
                memcpy(out_data, buf, copy);
                if ((int)*out_len > copy) ((char*)out_data)[copy] = '\0';
            }
            *out_len = strlen(buf);
            return XG_OK;
        }
/* ---- 升级命令 ---- */
        case XG_CMD_FW_TRANSFER: {
            /* data = "url\0localname\0" */
            static char s_url[256] = {0};
            static char s_localname[64] = {0};
            memset(s_url, 0, sizeof(s_url));
            memset(s_localname, 0, sizeof(s_localname));

            if (in_data && in_len > 0) {
                const char *p = in_data;
                int urllen = 0;
                while (urllen < (int)in_len && urllen < 255 && p[urllen] != '\0') {
                    s_url[urllen] = p[urllen];
                    urllen++;
                }
                s_url[urllen] = '\0';
                int localoff = urllen + 1;
                if (localoff < (int)in_len) {
                    int i = 0;
                    while (localoff + i < (int)in_len && i < 63 && p[localoff + i] != '\0') {
                        s_localname[i] = p[localoff + i];
                        i++;
                    }
                    s_localname[i] = '\0';
                }
            }

            printf("[Core] FW_TRANSFER: url=%s local=%s\n",
                   s_url, s_localname);

            /* 同步下载：调用后等待完成，CLI 侧超时设长一些 */
            int r = xg1x2_upgrade_download(s_url[0] ? s_url : NULL,
                                             s_localname[0] ? s_localname : NULL,
                                             NULL);
            if (r == XG_UPG_OK) {
                snprintf(tmp, sizeof(tmp), "Download completed: ~/upgrade/pkg/%s",
                         s_localname[0] ? s_localname : "");
            } else {
                snprintf(tmp, sizeof(tmp), "Download failed: %s",
                         xg1x2_upgrade_strerror(r));
                ret = XG_ERR;
            }
            break;
        }

        case XG_CMD_FW_VERIFY: {
            /* data = "filepath\0hash_type(1B)\0expected_hash\0" */
           /* char path[256] = {0};
            xg_upg_hash_type_t ht = XG_UPG_HASH_NONE;
            char expected[128] = {0};
            if (in_data && in_len > 0) {
                int pos = 0;
               
                int i = 0;
                while (pos < (int)in_len && i < 255 && ((const char*)in_data)[pos] != '\0') {
                    path[i++] = ((const char*)in_data)[pos++];
                }
                path[i] = '\0';
                pos++; 
                
                if (pos < (int)in_len) {
                    ht = (xg_upg_hash_type_t)((const uint8_t*)in_data)[pos];
                    pos++; 
                }
                
                i = 0;
                while (pos < (int)in_len && i < 127 && ((const char*)in_data)[pos] != '\0') {
                    expected[i++] = ((const char*)in_data)[pos++];
                }
                expected[i] = '\0';
            }
            printf("[Core] FW_VERIFY: path=%s type=%d expected=%s\n", path, ht, expected);
            ret = xg1x2_upgrade_verify(
                path[0] ? path : NULL,
                ht,
                expected[0] ? expected : NULL);*/
            ret = do_verify(DOWNLOAD_UPGRADE_FILE_PATH);
            snprintf(tmp, sizeof(tmp), "%s",
                     ret == XG_UPG_OK ? "Verify OK" : "Verify failed");
            break;
        }

        case XG_CMD_FW_APPLY: {
            /* data = "filepath\0" */
           /* char path[256] = {0};
            if (in_data && in_len > 0) {
                int i = 0;
                while (i < 255 && i < (int)in_len && ((const char*)in_data)[i] != '\0') {
                    path[i] = ((const char*)in_data)[i];
                    i++;
                }
                path[i] = '\0';
            }
            printf("[Core] FW_APPLY: path=%s\n", path);
            ret = xg1x2_upgrade_apply(path[0] ? path : NULL);*/
            ret = do_apply();
            snprintf(tmp, sizeof(tmp), "%s",
                     ret == XG_UPG_OK ? "Apply OK" : "Apply failed");
            break;
        }

        case XG_CMD_FW_STATUS: {
            xg_upgrade_status_t st;
            ret = xg1x2_upgrade_status(&st);
            if (ret == XG_UPG_OK && out_data && out_len && *out_len >= sizeof(st)) {
                memcpy(out_data, &st, sizeof(st));
                *out_len = sizeof(st);
                return XG_OK;
            }
            snprintf(tmp, sizeof(tmp), "Upgrade status unavailable");
            break;
        }

        default:
            ret = XG_ERR_NOT_SUPPORTED;
            snprintf(tmp, sizeof(tmp), "Unknown command: %d", cmd);
            break;
    }

    /* 通用返回处理 */
    if (out_data && out_len) {
        if (ret == XG_OK && tmp[0]) {
            strncpy(out_data, tmp, *out_len - 1);
            ((char*)out_data)[*out_len - 1] = '\0';
            *out_len = strlen(out_data) + 1;
        } else if (ret != XG_OK) {
            snprintf(out_data, *out_len, "Error: %s", xg_strerror(ret));
            *out_len = strlen(out_data) + 1;
        }
    }

    return ret;
}

/* ============================================
 * 客户端连接处理
 * ============================================ */

static void* client_handler(void *arg)
{
    int client_fd = *(int*)arg;
    free(arg);

    printf("[Core] Client connected: fd=%d\n", client_fd);

    uint8_t type;
    uint16_t cmd;
    uint8_t recv_buf[4096];
    uint8_t send_buf[4096];
    uint32_t recv_len, send_len;
    int ret;

    while (g_running) {
        recv_len = sizeof(recv_buf);
        ret = xg_uds_recv(client_fd, &type, &cmd, recv_buf, &recv_len, 5000);

        if (ret == XG_ERR_TIMEOUT) {
            continue;
        } else if (ret != XG_OK) {
            printf("[Core] Client disconnected: fd=%d\n", client_fd);
            break;
        }

        printf("[Core] Received cmd=%d, type=%d, len=%d\n", cmd, type, recv_len);

        send_len = sizeof(send_buf);
        ret = xg_core_handle_cmd(cmd, recv_buf, recv_len, send_buf, &send_len);

        uint8_t rsp_type = (ret == XG_OK) ? XG_MSG_TYPE_RSP : XG_MSG_TYPE_RSP;
        xg_uds_send(client_fd, rsp_type, cmd, send_buf, send_len);
    }

    close(client_fd);
    return NULL;
}

/**
 * @brief 主循环
 */
static int core_main_loop(void)
{
    int ret;
    int maxfd;
    fd_set rfds;
    struct timeval tv;

    printf("[Core] Entering main loop...\n");

    while (g_running) {
        FD_ZERO(&rfds);
        FD_SET(g_uds_server->sockfd, &rfds);
        maxfd = g_uds_server->sockfd;

        tv.tv_sec = 1;
        tv.tv_usec = 0;

        ret = select(maxfd + 1, &rfds, NULL, NULL, &tv);

        if (ret < 0) {
            if (errno == EINTR) {
                continue;
            }
            printf("[Core] Select error: %s\n", strerror(errno));
            break;
        }

        if (ret == 0) {
            continue;
        }

        if (FD_ISSET(g_uds_server->sockfd, &rfds)) {
            int *client_fd = malloc(sizeof(int));
            if (!client_fd) {
                continue;
            }
            *client_fd = xg_uds_server_accept(g_uds_server);

            if (*client_fd >= 0) {
                pthread_t tid;
                if (pthread_create(&tid, NULL, client_handler, client_fd) != 0) {
                    int fd = *client_fd;
                    free(client_fd);
                    close(fd);
                } else {
                    pthread_detach(tid);
                }
            } else {
                free(client_fd);
            }
        }
    }

    return XG_OK;
}

/* ============================================
 * 主函数
 * ============================================ */

int main(int argc, char *argv[])
{
    int ret;

    printf("======================================\n");
    printf("  XG1X2 Optical Switch Core Service\n");
    printf("  Version: %s\n", XG1X2_VERSION_STR);
#if XG_ARCH_X86
    printf("  Mode: SIMULATION (x86)\n");
#else
    printf("  Mode: HARDWARE (ARM)\n");
#endif
    printf("======================================\n\n");

    xg_core_signal_init();

    /* 初始化GPIO（ARM真实，x86模拟） */
    printf("[Core] Initializing GPIO...\n");
    ret = xg_gpio_init();
    if (ret != XG_OK) {
        fprintf(stderr, "[Core] GPIO init failed: %d\n", ret);
    }

    /* 初始化日志系统 */
    printf("[Core] Initializing logging...\n");
    ret = xg_log_init();
    if (ret != XG_OK) {
        fprintf(stderr, "[Core] Log init failed: %d\n", ret);
    }
    xg_log(XG_LOG_INFO, LOG_SOURCE_CORE, "Core service started (v%s)", XG1X2_VERSION_STR);

    /* 初始化配置 */
    printf("[Core] Loading configuration...\n");
    ret = xg_config_load();
    if (ret != XG_OK) {
        fprintf(stderr, "[Core] Config load failed: %d\n", ret);
    }

//    /* 从配置文件恢复光路状态（掉电前保存的值）*/
//   if (g_switch_status.current_port == 1 || g_switch_status.current_port == 2) {
//        printf("[Core] Restoring optical switch port %d from config...\n",
//               g_switch_status.current_port);
//        xg_gpio_switch_set(g_switch_status.current_port);
//    } else {
//        printf("[Core] No saved switch port in config, current=%d\n",
//               g_switch_status.current_port);
//    }

    /* 初始化升级模块 */
    printf("[Core] Initializing upgrade module...\n");
    ret = xg1x2_upgrade_init();
    if (ret != XG_UPG_OK) {
        fprintf(stderr, "[Core] Upgrade init failed: %d\n", ret);
    }

    /* 初始化 VLAN 模块 */
    printf("[Core] Initializing VLAN module...\n");
    xg_vlan_init();

    /* 初始化 NTP 同步模块（从配置读取服务器和时区） */
    {
        xg_device_config_t *cfg = xg_config_get();
        printf("[Core] Initializing NTP module (server=%s, tz=%s)...\n",
               cfg->ntp_server, cfg->timezone);
        xg_ntp_init(cfg->ntp_server, cfg->timezone, cfg->ntp_interval);
    }

    /* 打开 Trap FIFO（光路切换事件通知） */
    mkdir(XG_RUN_DIR, 0755);
    unlink(XG_SWITCH_FIFO);  /* 确保不存在 */
    if (mkfifo(XG_SWITCH_FIFO, 0666) == 0) {
        printf("[Core] Created trap FIFO: %s\n", XG_SWITCH_FIFO);
    }
    g_trap_fifo_fd = open(XG_SWITCH_FIFO, O_WRONLY | O_NONBLOCK);
    if (g_trap_fifo_fd >= 0) {
        printf("[Core] Trap FIFO opened (write): %s\n", XG_SWITCH_FIFO);
    } else {
        int err = errno;  /* 捕获 errno（后续调用可能覆盖） */
        printf("[Core] Trap FIFO deferred (no reader yet, errno=%d: %s): %s\n",
               err, strerror(err), XG_SWITCH_FIFO);
        g_trap_fifo_fd = -1;
    }

    /* ARM：点亮系统运行灯；x86：模拟模式 */
#if XG_ARCH_ARM
    xg_gpio_power_led_set(XG_GPIO_LED_ON);
    /* 初始读取一次光路状态（同时更新PD21/PD22 LED）*/
    {
        xg_switch_state_t st;
        if (xg_gpio_switch_read(&st) == XG_OK) {
            printf("[Core] Initial switch: port=%d, PD0=%d, PD1=%d, status=%s\n",
                   (int)st.port, st.pd0_val, st.pd1_val,
                   st.status == XG_SWITCH_OK ? "OK" : "ERROR");
        }
    }
#endif

    /* 启动呼吸灯线程（仅PD20闪烁）*/
    start_breathing_led();
    /* 启动光电开关监控线程（读PD0/PD1 + 更新LED）*/
    start_switch_monitor();

    /* 创建UDS服务器 */
    printf("[Core] Creating UDS server: %s\n", XG1X2_CORE_SOCK);
    g_uds_server = xg_uds_server_create(XG1X2_CORE_SOCK);
    if (!g_uds_server) {
        fprintf(stderr, "[Core] UDS server create failed\n");
        return 1;
    }

    ret = xg_uds_server_start(g_uds_server, 10);
    if (ret != XG_OK) {
        fprintf(stderr, "[Core] UDS server start failed: %d\n", ret);
        return 1;
    }

    printf("[Core] Core service started successfully!\n");
    printf("[Core] Waiting for connections...\n\n");

    core_main_loop();

    /* 清理 */
    printf("[Core] Shutting down...\n");
    stop_switch_monitor();
    stop_breathing_led();
    xg_ntp_stop();

    if (g_trap_fifo_fd >= 0) {
        close(g_trap_fifo_fd);
        g_trap_fifo_fd = -1;
    }

    xg_gpio_deinit();

    xg_config_save();
    xg_log_stop();
    xg_uds_server_destroy(g_uds_server);

    printf("[Core] Exit.\n");
    return 0;
}
