/**
 * @file xg1x2_biz.c
 * @brief 业务逻辑实现
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>
#include <sys/sysinfo.h>
#include <sys/reboot.h>
#include <linux/reboot.h>

#include "../inc/xg1x2_core.h"
#include "../inc/xg1x2_config.h"
#include "../inc/xg1x2_ntp.h"
#include "../../driver/inc/xg1x2_gpio.h"
#include "../inc/xg1x2_common.h"
#include "../../log/inc/xg1x2_log.h"

/* 日志源定义（如果未在common.h定义）*/
#ifndef LOG_SOURCE_SWITCH
#define LOG_SOURCE_SWITCH LOG_SOURCE_CORE
#endif

/**
 * @brief 光路切换
 * x86: 写入配置文件
 * ARM: 调用GPIO驱动实际操作PD2/PD3
 */
int xg_biz_switch_set(int port)
{
    int ret;

    if (port != 1 && port != 2) {
        return XG_ERR_INVALID_PARAM;
    }

#if XG_ARCH_ARM
    /* ARM：调用GPIO驱动实际操作继电器 */
    ret = xg_gpio_switch_set(port);
    if (ret != XG_OK) {
        xg_log(XG_LOG_ERROR, LOG_SOURCE_SWITCH,
                "Switch to port%d failed: %d", port, ret);
        return ret;
    }
#endif

    /* 更新配置状态（x86和ARM都需要）*/
    xg_config_update_switch_status(port);

    /* 立即保存到配置文件（掉电不丢）*/
    xg_config_save();

    xg_log(XG_LOG_INFO, LOG_SOURCE_SWITCH,
            "Optical switch set to port %d", port);

    return XG_OK;
}

/**
 * @brief 获取当前光路
 * x86: 从配置文件读取
 * ARM: 读取GPIO状态
 */
int xg_biz_switch_get(void)
{
#if XG_ARCH_ARM
    xg_switch_state_t st;
    if (xg_gpio_switch_read(&st) == XG_OK) {
        return (int)st.port;
    }
    return 1; /* 默认光路1 */
#else
    xg_switch_status_t st;
    xg_config_get_switch_status(&st);
    return st.current_port;
#endif
}

/**
 * @brief 获取系统状态
 */
int xg_biz_get_sys_status(xg_sys_status_t *status)
{
    if (!status) {
        return XG_ERR_INVALID_PARAM;
    }

    struct sysinfo si;
    if (sysinfo(&si) != 0) {
        return XG_ERR;
    }

    /* CPU使用率 */
    static unsigned long last_idle = 0, last_total = 0;
    FILE *fp = fopen("/proc/stat", "r");
    if (fp) {
        char line[256];
        if (fgets(line, sizeof(line), fp)) {
            unsigned long user, nice, system, idle, iowait, irq, softirq;
            sscanf(line + 5, "%lu %lu %lu %lu %lu %lu %lu",
                   &user, &nice, &system, &idle, &iowait, &irq, &softirq);

            unsigned long total = user + nice + system + idle + iowait + irq + softirq;
            unsigned long idle_time = idle + iowait;

            if (last_total > 0) {
                unsigned long diff_total = total - last_total;
                unsigned long diff_idle = idle_time - last_idle;
                if (diff_total > 0) {
                    status->cpu_usage = 100.0 * (diff_total - diff_idle) / diff_total;
                }
            }

            last_idle = idle_time;
            last_total = total;
        }
        fclose(fp);
    } else {
        status->cpu_usage = 0.0;
    }

    /* 内存使用 */
    status->mem_total = si.totalram / 1024.0 / 1024.0;
    status->mem_free = si.freeram / 1024.0 / 1024.0;
    status->mem_usage = 100.0 * (status->mem_total - status->mem_free) / status->mem_total;

    /* 电源状态 */
    status->power_status = 1;

    /* 运行时间 */
    status->uptime = si.uptime;

    return XG_OK;
}

/**
 * @brief 获取设备信息
 */
int xg_biz_get_dev_info(xg_device_info_t *info)
{
    return xg_config_get_dev_info(info);
}

/**
 * @brief 设置配置
 */
int xg_biz_config_set(const char *key, const char *value)
{
    if (!key || !value) {
        return XG_ERR_INVALID_PARAM;
    }

    int ret = XG_OK;
    if (strcmp(key, "ip") == 0) {
        /* 空值（no ip address）或完整值（ip address A B C） */
        if (!value[0]) {
            /* 清除 IP */
            ret = xg_config_set_ip("", "", "");
            xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "IP address cleared");
        } else {
            char ip[16], netmask[16];
            if (sscanf(value, "%15s %15s", ip, netmask) >= 2) {
                /* 只修改 IP 和子网掩码，网关由 ip default-gateway 命令单独管理 */
                xg_device_config_t *cfg = xg_config_get();
                if (cfg) {
                    pthread_mutex_lock(&g_config_mutex);
                    XG_STRCPY(cfg->ip, ip);
                    XG_STRCPY(cfg->netmask, netmask);
                    pthread_mutex_unlock(&g_config_mutex);
                    ret = XG_OK;
                    xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "IP changed to %s/%s", ip, netmask);
                }
            }
        }
        return ret;
    } else if (strcmp(key, "netmask") == 0) {
        xg_device_config_t *cfg = xg_config_get();
        if (cfg) {
            ret = xg_config_set_ip(cfg->ip, value, cfg->gateway);
            xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "Netmask changed to %s", value);
        }
        return ret;
    } else if (strcmp(key, "gateway") == 0) {
        xg_device_config_t *cfg = xg_config_get();
        if (cfg) {
            ret = xg_config_set_ip(cfg->ip, cfg->netmask, value);
            xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "Gateway changed to %s", value);
        }
        return ret;
    } else if (strcmp(key, "hostname") == 0) {
        printf("[Biz] SET hostname='%s' value='%s'\n", key, value);
        int ret = xg_config_set_hostname(value);
        if (ret == XG_OK) {
            xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "Hostname changed to %s", value);
        }
        return ret;
    } else if (strcmp(key, "ssh") == 0) {
        int ret = xg_config_set_ssh(atoi(value));
        if (ret == XG_OK) {
            xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "SSH %s", atoi(value) ? "enabled" : "disabled");
        }
        return ret;
    } else if (strcmp(key, "telnet") == 0) {
        int ret = xg_config_set_telnet(atoi(value));
        if (ret == XG_OK) {
            xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "Telnet %s", atoi(value) ? "enabled" : "disabled");
        }
        return ret;
    } else if (strcmp(key, "log") == 0) {
        return xg_config_set_log(atoi(value));
    } else if (strcmp(key, "snmp_version") == 0) {
        return xg_config_set_snmp_version(value);
    } else if (strcmp(key, "snmp_community") == 0) {
        xg_device_config_t *cfg = xg_config_get();
        if (cfg) {
            strncpy(cfg->snmp_community, value, sizeof(cfg->snmp_community) - 1);
            cfg->snmp_community[sizeof(cfg->snmp_community) - 1] = '\0';
            xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "SNMP community set to '%s'", value);
            return XG_OK;
        }
        return XG_ERR;
    } else if (strcmp(key, "timezone") == 0) {
        return xg_config_set_timezone(value);
    } else if (strcmp(key, "ntp") == 0) {
        return xg_config_set_ntpserver(value);
    }
    return XG_ERR_NOT_SUPPORTED;
}

/**
 * @brief 获取配置
 */
int xg_biz_config_get(const char *key, char *value, int len)
{
    xg_device_config_t *cfg;

    if (!key || !value || len <= 0) {
        return XG_ERR_INVALID_PARAM;
    }

    cfg = xg_config_get();
    if (!cfg) {
        return XG_ERR;
    }

    if (strcmp(key, "ip") == 0) {
        snprintf(value, len, "%s", cfg->ip);
    } else if (strcmp(key, "netmask") == 0) {
        snprintf(value, len, "%s", cfg->netmask);
    } else if (strcmp(key, "gateway") == 0) {
        snprintf(value, len, "%s", cfg->gateway);
    } else if (strcmp(key, "hostname") == 0) {
        snprintf(value, len, "%s", cfg->hostname);
    } else if (strcmp(key, "ssh") == 0) {
        snprintf(value, len, "%d", cfg->ssh_enabled);
    } else if (strcmp(key, "telnet") == 0) {
        snprintf(value, len, "%d", cfg->telnet_enabled);
    } else if (strcmp(key, "log") == 0) {
        snprintf(value, len, "%d", cfg->log_enabled);
    } else if (strcmp(key, "snmp_version") == 0) {
        snprintf(value, len, "%s", cfg->snmp_version);
    } else if (strcmp(key, "snmp_community") == 0) {
        snprintf(value, len, "%s", cfg->snmp_community);
        return XG_OK;
    } else if (strcmp(key, "snmp_trap") == 0) {
        if (cfg->snmp_trap_addr[0][0]) {
            snprintf(value, len, "%s:%d", cfg->snmp_trap_addr[0], cfg->snmp_trap_port);
        }
    } else if (strcmp(key, "timezone") == 0) {
        snprintf(value, len, "%s", cfg->timezone);
    } else if (strcmp(key, "ntp") == 0) {
        snprintf(value, len, "%s", cfg->ntp_server);        
    } else {
        return XG_ERR_NOT_FOUND;
    }

    return XG_OK;
}

/**
 * @brief 重启设备
 */
int xg_biz_reboot(void)
{
    xg_log(XG_LOG_WARN, LOG_SOURCE_SYSTEM, "System rebooting...");
    xg_config_save();
    printf("[Core] System will reboot in 3 seconds...\n");
    xg_watchdog_close();   // 停喂狗线程 + disarm，看门狗不再触发复位
    sleep(3);
    sync();
    reboot(LINUX_REBOOT_CMD_RESTART);
    return XG_OK;
}

/**
 * @brief 恢复出厂设置
 */
int xg_biz_restore(void)
{
    xg_log(XG_LOG_WARN, LOG_SOURCE_SYSTEM, "Restoring factory defaults");
    unlink(XG1X2_LOG_CLI_FILE);
    unlink(XG1X2_LOG_SYS_FILE);
    xg_config_restore();
    return xg_biz_reboot();
}

/**
 * @brief 获取日志（按页码）
 * @param log_buf 输出缓冲区
 * @param max_len 缓冲区大小
 * @param page 页码（1-based，1=最新页，每页10行）
 */
int xg_biz_get_log(char *log_buf, int max_len, int page)
{
    if (!log_buf || max_len <= 0 || page < 1) {
        return XG_ERR_INVALID_PARAM;
    }
    if (page > 120) page = 120;
    return xg_log_get(XG1X2_LOG_CLI_FILE, log_buf, max_len, page);
}

int xg_biz_get_syslog(char *log_buf, int max_len, int page)
{
    if (!log_buf || max_len <= 0 || page < 1) {
        return XG_ERR_INVALID_PARAM;
    }
    if (page > 120) page = 120;
    return xg_log_get("/mnt/UDISK/xg1x2/log/xg1x2.log", log_buf, max_len, page);
}

/**
 * @brief 触发一次 NTP 立即同步
 */
int xg_biz_ntp_sync(void)
{
    return xg_ntp_sync_once();
}

/**
 * @brief 获取 NTP 状态信息
 */
int xg_biz_ntp_get_info(xg_ntp_info_t *info)
{
    if (!info) return XG_ERR_INVALID_PARAM;
    xg_ntp_get_info(info);
    return XG_OK;

}


/**
 * @brief 设置时区
 */
int xg_biz_ntp_set_timezone(const char *tz)
{
    if (!tz || !tz[0]) return XG_ERR_INVALID_PARAM;
    int ret = xg_ntp_set_timezone(tz);
    if (ret == XG_OK) {
        xg_config_set_timezone(tz);
    }
    return ret;
}

/**
 * @brief 设置ntp server
 */
int xg_biz_ntp_set_ntpserver(const char *ns)
{
    if (!ns || !ns[0]) return XG_ERR_INVALID_PARAM;
    int ret = xg_ntp_set_ntpserver(ns);
    if (ret == XG_OK) {
        xg_config_set_ntpserver(ns);
    }
    return ret;
}
