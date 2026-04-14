/**
 * @file xg1x2_config.c
 * @brief 配置管理实现
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <pthread.h>
#include <sys/stat.h>
#include <time.h>

#include "../inc/xg1x2_config.h"
#include "../inc/xg1x2_common.h"
#include "../../driver/inc/xg1x2_gpio.h"

/* 全局配置 */
/* 用户数据库文件 */
#define USER_FILE  XG1X2_CONFIG_DIR "/users"
xg_device_config_t g_config;
static xg_device_info_t g_dev_info;
xg_switch_status_t g_switch_status;
pthread_mutex_t g_config_mutex = PTHREAD_MUTEX_INITIALIZER;
static int g_config_loaded = 0;

/* 默认设备信息（UBoot env 存在时会被覆盖） */
static const xg_device_info_t g_default_dev_info = {
    .model = "OSW-BOX-1U-A",
    .hw_version = "1.0",
    .sw_version = "1.0.0",
    .boot_version = "1.0.0",
    .serial = "XG1X2-DEFAULT-001",
    .mac = "00:11:22:33:44:55",
    .manufacturer = "",
    .uptime = 0,
};

/* 默认配置 */
static const xg_device_config_t g_default_config = {
    .ip = "192.168.5.88",
    .netmask = "255.255.255.0",
    .gateway = "192.168.5.1",
    .hostname = "Micas",
    .cli_passwd = "admin",
    .prompt_name = "Micas",
    .telnet_enabled = 0,
    .ssh_enabled = 1,
    .log_enabled = 1,
    .snmp_port = 161,
    .snmp_version = "v2c",
    .snmp_community = "public",
    .snmp_trap_port = 162,
    .syslog_port = 514,
    .timezone = "Asia/Tokyo",
    .ntp_server = "pool.ntp.org",
};

/**
 * @brief 初始化配置模块
 */
static int config_module_init(void)
{
    if (g_config_loaded) {
        return XG_OK;
    }

    memcpy(&g_config, &g_default_config, sizeof(g_config));
    memcpy(&g_dev_info, &g_default_dev_info, sizeof(g_dev_info));

    g_switch_status.current_port = 1;
    g_switch_status.switch_count = 0;
    g_switch_status.last_switch_time = 0;

    g_config_loaded = 1;
    return XG_OK;
}

/**
 * @brief 读取 UBoot 环境变量（通过 fw_printenv 命令）
 * @param key 环境变量名
 * @param buf 输出缓冲区
 * @param buflen 缓冲区长度
 * @return 0=成功，-1=失败
 */
static int read_uboot_env(const char *key, char *buf, int buflen)
{
    if (!key || !buf || buflen <= 0) return -1;
    buf[0] = '\0';

    char cmd[128];
    snprintf(cmd, sizeof(cmd), "fw_printenv %s 2>/dev/null", key);

    FILE *fp = popen(cmd, "r");
    if (!fp) return -1;

    char line[256] = {0};
    char *out = fgets(line, sizeof(line), fp);
    int ret = -1;

    if (out) {
        /* fw_printenv 输出格式: key=value */
        char *eq = strchr(line, '=');
        if (eq) {
            int len = strlen(eq + 1);
            while (len > 0 && (eq[len] == '\n' || eq[len] == '\r' || eq[len] == ' ')) len--;
            int copylen = (len < buflen - 1) ? len : buflen - 1;
            strncpy(buf, eq + 1, copylen);
            buf[copylen] = '\0';
            ret = 0;
        }
    }
    pclose(fp);
    return ret;
}

/**
 * @brief 从 UBoot 环境变量获取设备信息
 * 通过 fw_printenv 读取 UBoot env 分区中的 product_model / product_sn
 */
static void load_device_info_from_env(void)
{
    char val[64];

    if (read_uboot_env("product_model", val, sizeof(val)) == 0 && val[0]) {
        XG_STRCPY(g_dev_info.model, val);
    }

    if (read_uboot_env("product_sn", val, sizeof(val)) == 0 && val[0]) {
        XG_STRCPY(g_dev_info.serial, val);
    }

    if (read_uboot_env("hw_version", val, sizeof(val)) == 0 && val[0]) {
        XG_STRCPY(g_dev_info.hw_version, val);
    }

    if (read_uboot_env("sw_version", val, sizeof(val)) == 0 && val[0]) {
        XG_STRCPY(g_dev_info.sw_version, val);
    }

    if (read_uboot_env("boot_version", val, sizeof(val)) == 0 && val[0]) {
        XG_STRCPY(g_dev_info.boot_version, val);
    }

    /* 从 UBoot 环境变量读取 MAC 地址 */
    if (read_uboot_env("ethaddr", val, sizeof(val)) == 0 && val[0]) {
        XG_STRCPY(g_dev_info.mac, val);
    }
}

/**
 * @brief 确保所有必要目录存在（幂等，已存在则跳过）
 */
static int config_mkdir(void)
{
    mkdir(XG_UDISK_ROOT, 0755);
    mkdir(XG1X2_CONFIG_DIR, 0755);
    mkdir(XG1X2_LOG_DIR, 0755);
    mkdir(XG1X2_SCRIPTS_DIR, 0755);
    mkdir(XG1X2_UPG_DIR, 0755);
    mkdir(XG1X2_UPG_PKG_DIR, 0755);
    mkdir(XG1X2_UPG_TMP_DIR, 0755);
    mkdir(XG1X2_RUN_DIR, 0755);
    return XG_OK;
}

/**
 * @brief 辅助函数：复制文件（用于首次部署启动脚本）
 */
static int copy_file(const char *src, const char *dst)
{
    FILE *fin = fopen(src, "rb");
    if (!fin) return -1;
    FILE *fout = fopen(dst, "wb");
    if (!fout) { fclose(fin); return -1; }
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), fin)) > 0) {
        fwrite(buf, 1, n, fout);
    }
    fclose(fin);
    fclose(fout);
    return 0;
}

/**
 * @brief 首次启动时自动部署启动脚本（幂等，已存在则跳过）
 */
static int config_deploy_scripts(void)
{
    const char *src, *dst;

    src = "/usr/bin/start_all.sh";
    dst = XG1X2_SCRIPTS_DIR "/start_all.sh";
    if (access(dst, F_OK) != 0) {
        if (copy_file(src, dst) == 0) {
            chmod(dst, 0755);
            printf("[Config] Deployed: %s\n", dst);
        } else {
            printf("[Config] Warning: %s not found, skip\n", src);
        }
    }

    src = "/usr/bin/stop_all.sh";
    dst = XG1X2_SCRIPTS_DIR "/stop_all.sh";
    if (access(dst, F_OK) != 0) {
        if (copy_file(src, dst) == 0) {
            chmod(dst, 0755);
            printf("[Config] Deployed: %s\n", dst);
        } else {
            printf("[Config] Warning: %s not found, skip\n", src);
        }
    }

    return XG_OK;
}

/**
 * @brief 保存配置到JSON文件
 */
static int config_save_to_file(void)
{
    printf("[Config] Saving: hostname='%s' ip='%s' switch_port=%d\n",
           g_config.hostname, g_config.ip, g_switch_status.current_port);

    FILE *fp = fopen(XG1X2_CONFIG_FILE, "w");
    if (!fp) {
        return XG_ERR;
    }

    fprintf(fp, "{\n");
    fprintf(fp, "  \"ip\": \"%s\",\n", g_config.ip);
    fprintf(fp, "  \"netmask\": \"%s\",\n", g_config.netmask);
    fprintf(fp, "  \"gateway\": \"%s\",\n", g_config.gateway);
    fprintf(fp, "  \"hostname\": \"%s\",\n", g_config.hostname);
    fprintf(fp, "  \"cli_passwd\": \"%s\",\n", g_config.cli_passwd);
    fprintf(fp, "  \"prompt_name\": \"%s\",\n", g_config.prompt_name);
    fprintf(fp, "  \"telnet_enabled\": %d,\n", g_config.telnet_enabled);
    fprintf(fp, "  \"ssh_enabled\": %d,\n", g_config.ssh_enabled);
    fprintf(fp, "  \"log_enabled\": %d,\n", g_config.log_enabled);
    fprintf(fp, "  \"snmp_port\": %d,\n", g_config.snmp_port);
    fprintf(fp, "  \"snmp_version\": \"%s\",\n", g_config.snmp_version);
    fprintf(fp, "  \"snmp_community\": \"%s\",\n", g_config.snmp_community);
    fprintf(fp, "  \"snmp_trap_port\": %d,\n", g_config.snmp_trap_port);
    fprintf(fp, "  \"syslog_1\": \"%s\",\n",
            g_config.syslog_addr[0][0] ? g_config.syslog_addr[0] : "");
    fprintf(fp, "  \"syslog_2\": \"%s\",\n",
            g_config.syslog_addr[1][0] ? g_config.syslog_addr[1] : "");
    fprintf(fp, "  \"syslog_3\": \"%s\",\n",
            g_config.syslog_addr[2][0] ? g_config.syslog_addr[2] : "");
    fprintf(fp, "  \"syslog_4\": \"%s\",\n",
            g_config.syslog_addr[3][0] ? g_config.syslog_addr[3] : "");
    fprintf(fp, "  \"syslog_5\": \"%s\",\n",
            g_config.syslog_addr[4][0] ? g_config.syslog_addr[4] : "");
    fprintf(fp, "  \"syslog_6\": \"%s\",\n",
            g_config.syslog_addr[5][0] ? g_config.syslog_addr[5] : "");
    fprintf(fp, "  \"timezone\": \"%s\",\n", g_config.timezone);
    fprintf(fp, "  \"ntp_server\": \"%s\",\n", g_config.ntp_server);
    fprintf(fp, "  \"serial_dev\": \"%s\",\n",
            g_config.serial_dev[0] ? g_config.serial_dev : "/dev/ttyAS0");
    fprintf(fp, "  \"switch_port\": %d,\n", g_switch_status.current_port);
    fprintf(fp, "  \"switch_count\": %d\n", g_switch_status.switch_count);
    fprintf(fp, "}\n");

    fclose(fp);
    return XG_OK;
}

/**
 * @brief 从JSON文件加载配置
 */
static int config_load_from_file(void)
{
    FILE *fp = fopen(XG1X2_CONFIG_FILE, "r");
    if (!fp) {
        /* 文件不存在，使用默认配置，并保存 */
        return config_save_to_file();
    }

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;

        if (strncmp(p, "\"ip\"", 4) == 0) {
            sscanf(p, "\"ip\": \"%[^\"]\"", g_config.ip);
        } else if (strncmp(p, "\"netmask\"", 9) == 0) {
            sscanf(p, "\"netmask\": \"%[^\"]\"", g_config.netmask);
        } else if (strncmp(p, "\"gateway\"", 9) == 0) {
            sscanf(p, "\"gateway\": \"%[^\"]\"", g_config.gateway);
 //       } else if (strncmp(p, "\"hostname\"", 10) == 0) {
 //           sscanf(p, "\"hostname\": \"%[^\"]\"", g_config.hostname);
        } else if (strncmp(p, "\"cli_passwd\"", 12) == 0) {
            sscanf(p, "\"cli_passwd\": \"%[^\"]\"", g_config.cli_passwd);
        } else if (strncmp(p, "\"prompt_name\"", 13) == 0) {
            sscanf(p, "\"prompt_name\": \"%[^\"]\"", g_config.prompt_name);
        } else if (strncmp(p, "\"telnet_enabled\"", 16) == 0) {
            sscanf(p, "\"telnet_enabled\": %d", &g_config.telnet_enabled);
        } else if (strncmp(p, "\"ssh_enabled\"", 13) == 0) {
            sscanf(p, "\"ssh_enabled\": %d", &g_config.ssh_enabled);
        } else if (strncmp(p, "\"log_enabled\"", 12) == 0) {
            sscanf(p, "\"log_enabled\": %d", &g_config.log_enabled);
        } else if (strncmp(p, "\"switch_port\"", 13) == 0) {
            sscanf(p, "\"switch_port\": %d", &g_switch_status.current_port);
        } else if (strncmp(p, "\"switch_count\"", 14) == 0) {
            sscanf(p, "\"switch_count\": %d", &g_switch_status.switch_count);
        } else if (strncmp(p, "\"snmp_port\"", 11) == 0) {
            sscanf(p, "\"snmp_port\": %d", &g_config.snmp_port);
        } else if (strncmp(p, "\"snmp_version\"", 14) == 0) {
            sscanf(p, "\"snmp_version\": \"%[^\"]\"", g_config.snmp_version);
        } else if (strncmp(p, "\"snmp_community\"", 16) == 0) {
            sscanf(p, "\"snmp_community\": \"%[^\"]\"", g_config.snmp_community);
        } else if (strncmp(p, "\"snmp_trap_port\"", 16) == 0) {
            sscanf(p, "\"snmp_trap_port\": %d", &g_config.snmp_trap_port);
        } else if (strncmp(p, "\"syslog_port\"", 13) == 0) {
            sscanf(p, "\"syslog_port\": %d", &g_config.syslog_port);
        } else if (strncmp(p, "\"syslog_1\"", 10) == 0) {
            char tmp[128] = {0};
            sscanf(p, "\"syslog_1\": \"%127[^\"]\"", tmp);
            if (tmp[0]) {
                char *colon = strchr(tmp, ':');
                int port = 514;
                if (colon) { *colon = '\0'; port = atoi(colon + 1); }
                snprintf(g_config.syslog_addr[0], sizeof(g_config.syslog_addr[0]), "%s:%d", tmp, port);
            }
        } else if (strncmp(p, "\"syslog_2\"", 10) == 0) {
            char tmp[128] = {0};
            sscanf(p, "\"syslog_2\": \"%127[^\"]\"", tmp);
            if (tmp[0]) {
                char *colon = strchr(tmp, ':');
                int port = 514;
                if (colon) { *colon = '\0'; port = atoi(colon + 1); }
                snprintf(g_config.syslog_addr[1], sizeof(g_config.syslog_addr[1]), "%s:%d", tmp, port);
            }
        } else if (strncmp(p, "\"syslog_3\"", 10) == 0) {
            char tmp[128] = {0};
            sscanf(p, "\"syslog_3\": \"%127[^\"]\"", tmp);
            if (tmp[0]) {
                char *colon = strchr(tmp, ':');
                int port = 514;
                if (colon) { *colon = '\0'; port = atoi(colon + 1); }
                snprintf(g_config.syslog_addr[2], sizeof(g_config.syslog_addr[2]), "%s:%d", tmp, port);
            }
        } else if (strncmp(p, "\"syslog_4\"", 10) == 0) {
            char tmp[128] = {0};
            sscanf(p, "\"syslog_4\": \"%127[^\"]\"", tmp);
            if (tmp[0]) {
                char *colon = strchr(tmp, ':');
                int port = 514;
                if (colon) { *colon = '\0'; port = atoi(colon + 1); }
                snprintf(g_config.syslog_addr[3], sizeof(g_config.syslog_addr[3]), "%s:%d", tmp, port);
            }
        } else if (strncmp(p, "\"syslog_5\"", 10) == 0) {
            char tmp[128] = {0};
            sscanf(p, "\"syslog_5\": \"%127[^\"]\"", tmp);
            if (tmp[0]) {
                char *colon = strchr(tmp, ':');
                int port = 514;
                if (colon) { *colon = '\0'; port = atoi(colon + 1); }
                snprintf(g_config.syslog_addr[4], sizeof(g_config.syslog_addr[4]), "%s:%d", tmp, port);
            }
        } else if (strncmp(p, "\"syslog_6\"", 10) == 0) {
            char tmp[128] = {0};
            sscanf(p, "\"syslog_6\": \"%127[^\"]\"", tmp);
            if (tmp[0]) {
                char *colon = strchr(tmp, ':');
                int port = 514;
                if (colon) { *colon = '\0'; port = atoi(colon + 1); }
                snprintf(g_config.syslog_addr[5], sizeof(g_config.syslog_addr[5]), "%s:%d", tmp, port);
            }
        } else if (strncmp(p, "\"syslog_2\"", 10) == 0) {
            sscanf(p, "\"syslog_2\": \"%[^\"]\"", g_config.syslog_addr[1]);
        } else if (strncmp(p, "\"syslog_3\"", 10) == 0) {
            sscanf(p, "\"syslog_3\": \"%[^\"]\"", g_config.syslog_addr[2]);
        } else if (strncmp(p, "\"syslog_4\"", 10) == 0) {
            sscanf(p, "\"syslog_4\": \"%[^\"]\"", g_config.syslog_addr[3]);
        } else if (strncmp(p, "\"syslog_5\"", 10) == 0) {
            sscanf(p, "\"syslog_5\": \"%[^\"]\"", g_config.syslog_addr[4]);
        } else if (strncmp(p, "\"syslog_6\"", 10) == 0) {
            sscanf(p, "\"syslog_6\": \"%[^\"]\"", g_config.syslog_addr[5]);
        } else if (strncmp(p, "\"timezone\"", 10) == 0) {
            sscanf(p, "\"timezone\": \"%[^\"]\"", g_config.timezone);
        } else if (strncmp(p, "\"ntp_server\"", 12) == 0) {
            sscanf(p, "\"ntp_server\": \"%[^\"]\"", g_config.ntp_server);            
        } else if (strncmp(p, "\"serial_dev\"", 12) == 0) {
            sscanf(p, "\"serial_dev\": \"%[^\"]\"", g_config.serial_dev);
        }
    }

    fclose(fp);

    char sys_host[64];
    if (gethostname(sys_host, sizeof(sys_host) - 1) == 0)
        XG_STRCPY(g_config.hostname, sys_host);
    else
        XG_STRCPY(g_config.hostname, g_default_config.hostname);

    return XG_OK;
}

/**
 * @brief 加载配置
 */
int xg_config_load(void)
{
    pthread_mutex_lock(&g_config_mutex);

    config_module_init();
    load_device_info_from_env();
    config_mkdir();
    config_deploy_scripts();
    config_load_from_file();
    xg_config_load_users();  /* 加载本地用户数据库 */

    /* x86模式下：光路状态从配置文件读取 */
#if XG_ARCH_X86
    /* g_switch_status.current_port 已在 config_load_from_file 中加载 */
#endif

    pthread_mutex_unlock(&g_config_mutex);

    return XG_OK;
}

/**
 * @brief 保存配置到内存
 */
int xg_config_save(void)
{
    int ret;

    pthread_mutex_lock(&g_config_mutex);
    ret = config_save_to_file();

    /* 保存成功后，同步更新 /etc/rsyslog.d/xg1x2.conf（供系统 rsyslogd 参考，用户可自行配置）*/
    if (ret == XG_OK) {
        FILE *fp = fopen("/etc/rsyslog.d/xg1x2.conf", "w");
        if (fp) {
            fprintf(fp, "# XG1X2 Syslog forwarding rules (auto-generated by write memory)\n");
            fprintf(fp, "# Note: xg1x2 now sends syslog directly via UDP, this file is for reference only.\n\n");
            for (int i = 0; i < 6; i++) {
                if (g_config.syslog_addr[i][0]) {
                    fprintf(fp, "*.* @@%s\n", g_config.syslog_addr[i]);
                }
            }
            fclose(fp);
        }
    }

    pthread_mutex_unlock(&g_config_mutex);

    return ret;
}

/**
 * @brief 刷写配置到磁盘
 */
int xg_config_flush(void)
{
    return xg_config_save();
}

/**
 * @brief 获取配置指针
 */
xg_device_config_t* xg_config_get(void)
{
    return &g_config;
}

/**
 * @brief 设置IP
 */
int xg_config_set_ip(const char *ip, const char *netmask, const char *gateway)
{
    if (!ip || !netmask || !gateway) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);
    XG_STRCPY(g_config.ip, ip);
    XG_STRCPY(g_config.netmask, netmask);
    XG_STRCPY(g_config.gateway, gateway);
    pthread_mutex_unlock(&g_config_mutex);

    return XG_OK;
}

/**
 * @brief 设置主机名
 */
int xg_config_set_hostname(const char *hostname)
{
    if (!hostname) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);
    XG_STRCPY(g_config.hostname, hostname);
    pthread_mutex_unlock(&g_config_mutex);

    /* 立即设置 Linux 系统主机名（立即生效，无需重启） */
    if (sethostname(hostname, strlen(hostname)) != 0) {
        printf("[Config] sethostname failed: %s\n", strerror(errno));
    }

    /* 同时写入 /etc/hostname（持久化，重启后仍然生效） */
    FILE *fp = fopen("/etc/hostname", "w");
    if (fp) {
        fprintf(fp, "%s\n", hostname);
        fclose(fp);
    } else {
        printf("[Config] Failed to write /etc/hostname: %s\n", strerror(errno));
    }

    return XG_OK;
}

const char* xg_config_get_hostname(void)
{
    return g_config.hostname;
}

int xg_config_set_prompt_name(const char *prompt_name)
{
    if (!prompt_name) {
        return XG_ERR_INVALID_PARAM;
    }
    XG_STRCPY(g_config.prompt_name, prompt_name);
    return XG_OK;
}

const char* xg_config_get_prompt_name(void)
{
    return g_config.prompt_name;
}

int xg_config_set_cli_passwd(const char *passwd)
{
    if (!passwd) {
        return XG_ERR_INVALID_PARAM;
    }
    pthread_mutex_lock(&g_config_mutex);
    XG_STRCPY(g_config.cli_passwd, passwd);
    pthread_mutex_unlock(&g_config_mutex);
    xg_config_save();
    return XG_OK;
}

const char* xg_config_get_cli_passwd(void)
{
    return g_config.cli_passwd;
}

/**
 * @brief 设置SSH使能
 */
int xg_config_set_ssh(int enable)
{
    pthread_mutex_lock(&g_config_mutex);
    g_config.ssh_enabled = enable ? 1 : 0;
    pthread_mutex_unlock(&g_config_mutex);
    return XG_OK;
}

/**
 * @brief 设置Telnet使能
 */
int xg_config_set_telnet(int enable)
{
    pthread_mutex_lock(&g_config_mutex);
    g_config.telnet_enabled = enable ? 1 : 0;
    pthread_mutex_unlock(&g_config_mutex);
    return XG_OK;
}

/**
 * @brief 设置日志使能
 */
int xg_config_set_log(int enable)
{
    pthread_mutex_lock(&g_config_mutex);
    g_config.log_enabled = enable ? 1 : 0;
    pthread_mutex_unlock(&g_config_mutex);
    return XG_OK;
}

/**
 * @brief 设置SNMP版本
 */
int xg_config_set_snmp_version(const char *version)
{
    if (!version) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);
    XG_STRCPY(g_config.snmp_version, version);
    pthread_mutex_unlock(&g_config_mutex);
    return XG_OK;
}

/**
 * @brief 设置SNMP Trap目标
 */
int xg_config_set_snmp_trap(int idx, const char *addr, int port)
{
    if (idx < 0 || idx >= 3 || !addr) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);
    snprintf(g_config.snmp_trap_addr[idx], sizeof(g_config.snmp_trap_addr[idx]),
             "%s:%d", addr, port);
    pthread_mutex_unlock(&g_config_mutex);
    return XG_OK;
}

/**
 * @brief 设置Syslog目标
 */
int xg_config_set_syslog(int idx, const char *addr, int port)
{
    if (idx < 0 || idx >= 3 || !addr) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);
    snprintf(g_config.syslog_addr[idx], sizeof(g_config.syslog_addr[idx]),
             "%s:%d", addr, port);
    pthread_mutex_unlock(&g_config_mutex);
    return XG_OK;
}

/**
 * @brief 设置时区
 */
int xg_config_set_timezone(const char *timezone)
{
    if (!timezone) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);
    XG_STRCPY(g_config.timezone, timezone);
    pthread_mutex_unlock(&g_config_mutex);
    return XG_OK;
}

/**
 * @brief 设置ntp server
 */
int xg_config_set_ntpserver(const char *ntpserver)
{
    if (!ntpserver) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);
    XG_STRCPY(g_config.ntp_server, ntpserver);
    pthread_mutex_unlock(&g_config_mutex);
    return XG_OK;
}

const char* xg_config_get_serial_dev(void)
{
    if (g_config.serial_dev[0]) return g_config.serial_dev;
    return "/dev/ttyAS0";
}

/**
 * @brief 恢复出厂设置
 */
int xg_config_restore(void)
{
    pthread_mutex_lock(&g_config_mutex);

    memcpy(&g_config, &g_default_config, sizeof(g_config));

#if XG_ARCH_ARM
    /* 切换光路到 Port1（安全优先） */
    xg_gpio_switch_set(1);
#endif

    g_switch_status.current_port = 1;
    g_switch_status.switch_count = 0;
    g_switch_status.last_switch_time = 0;

    pthread_mutex_unlock(&g_config_mutex);

    /* 删除配置文件，触发重新初始化 */
    unlink(XG1X2_CONFIG_FILE);
    unlink(USER_FILE);

    /* 删除 VLAN 配置 */
    unlink(XG1X2_CONFIG_DIR "/vlan.json");

    /* 删除 SNMP Trap 配置 */
    unlink(XG1X2_SNMPTRAP_FILE);

#if XG_ARCH_ARM
    /* 清理 Linux VLAN 接口（如 mgmt0.10 等） */
    system("for v in $(ip link show 2>/dev/null | grep -oP 'mgmt0\\.\\K[0-9]+'); do ip link del mgmt0.$v 2>/dev/null; done");
#endif

    return XG_OK;
}

/**
 * @brief 获取设备信息
 */
int xg_config_get_dev_info(xg_device_info_t *info)
{
    if (!info) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);

    memcpy(info, &g_dev_info, sizeof(*info));
    info->uptime = time(NULL);

    pthread_mutex_unlock(&g_config_mutex);

    return XG_OK;
}

/**
 * @brief 获取光路状态
 * x86: 从内存状态读取（由xg_biz_switch_get间接从config读取）
 * ARM: 从GPIO读取真实硬件状态
 */
int xg_config_get_switch_status(xg_switch_status_t *status)
{
    if (!status) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);

#if XG_ARCH_ARM
    /* ARM真实硬件：从GPIO读取 */
    g_switch_status.current_port = xg_gpio_switch_get();
#endif
    /* x86: g_switch_status.current_port 已在config_load_from_file或xg_config_update_switch_status中维护 */

    memcpy(status, &g_switch_status, sizeof(*status));

    pthread_mutex_unlock(&g_config_mutex);

    return XG_OK;
}

/**
 * @brief 获取配置文件中保存的光路端口（不从硬件读取，用于与硬件状态比较）
 */
int xg_config_get_switch_port_saved(void)
{
    pthread_mutex_lock(&g_config_mutex);
    int port = g_switch_status.current_port;
    pthread_mutex_unlock(&g_config_mutex);
    return port;
}

/**
 * @brief 更新光路状态
 */
int xg_config_update_switch_status(int port)
{
    pthread_mutex_lock(&g_config_mutex);

    g_switch_status.current_port = port;
    g_switch_status.switch_count++;
    g_switch_status.last_switch_time = time(NULL);

    pthread_mutex_unlock(&g_config_mutex);

    return XG_OK;
}

/* ============================================
 * 密码管理
 * ============================================ */

/**
 * @brief 获取特权模式密码（明文）
 * @return 0成功, 负值失败
 */
int xg_config_get_password(char *pwd, int pwd_len)
{
    if (!pwd || pwd_len <= 0) {
        return XG_ERR_INVALID_PARAM;
    }
    snprintf(pwd, pwd_len, "%s", g_config.cli_passwd);
    return XG_OK;
}

/**
 * @brief 设置特权模式密码（明文）
 * @return 0成功, 负值失败
 */
int xg_config_set_password(const char *pwd)
{
    if (!pwd) {
        return XG_ERR_INVALID_PARAM;
    }
    return xg_config_set_cli_passwd(pwd);
}

/**
 * @brief 验证特权模式密码
 * @return 0成功(密码正确), 负值失败
 */
int xg_config_check_password(const char *input_pwd)
{
    char stored_pwd[64];

    if (!input_pwd) {
        return XG_ERR_INVALID_PARAM;
    }

    xg_config_get_password(stored_pwd, sizeof(stored_pwd));

    if (strcmp(stored_pwd, input_pwd) == 0) {
        return XG_OK;
    }

    return XG_ERR_AUTH_FAILED;
}

/**
 * @brief 重置特权模式密码为默认密码
 */
int xg_config_reset_password(void)
{
    return xg_config_set_password("admin");
}

/* ============================================
 * 本地用户账户数据库
 * ============================================ */

/* 用户表（运行时） */
static xg_user_t g_users[XG_MAX_USERS];
static int       g_user_count = 0;
static pthread_mutex_t g_user_mutex = PTHREAD_MUTEX_INITIALIZER;


/**
 * @brief 计算密码 SHA256 hash（简单实现：直接存明文+前缀用于演示）
 *
 * 生产环境建议：用 openssl EVP 或 mbedtls 库计算 SHA256。
 * 这里用简化版：存储 "sha256:<hex>" 格式。
 */
static int password_hash(const char *password, char *hash_out, int hash_len)
{
    if (!password || !hash_out || hash_len < XG_MAX_PASSWORD_LEN) {
        return -1;
    }

    /* 简化实现：存明文（生产环境应改为 SHA256）
     * 用 $1$ 前缀标记，便于以后升级到真实 hash */
    snprintf(hash_out, hash_len, "$1$%s", password);
    return 0;
}

static int password_verify(const char *password, const char *stored_hash)
{
    if (!password || !stored_hash) return 0;

    /* 前缀 $1$ = 简化 hash（明文存储，测试用）*/
    if (strncmp(stored_hash, "$1$", 3) == 0) {
        const char *stored_pwd = stored_hash + 3;
        return strcmp(password, stored_pwd) == 0;
    }
    /* TODO: 真实 SHA256 校验 */
    return strcmp(password, stored_hash) == 0;
}

/**
 * @brief 加载用户数据库
 */
int xg_config_load_users(void)
{
    pthread_mutex_lock(&g_user_mutex);

    FILE *fp = fopen(USER_FILE, "r");
    if (!fp) {
        /* 出厂默认：只有 root */
                /* root: priv=15, direct to privilege mode */
        strncpy(g_users[0].username, "root", sizeof(g_users[0].username) - 1);
        password_hash("root", g_users[0].password_hash, sizeof(g_users[0].password_hash));
        g_users[0].privilege = 15;
        g_users[0].active = 1;
        /* operator: priv=5, user mode on login, need priv-pass to elevate */
        strncpy(g_users[1].username, "operator", sizeof(g_users[1].username) - 1);
        password_hash("operator", g_users[1].password_hash, sizeof(g_users[1].password_hash));
        g_users[1].privilege = 5;
        g_users[1].active = 1;
        g_user_count = 2;
        pthread_mutex_unlock(&g_user_mutex);
        printf("[Config] No user file found, creating default: root(priv=15), operator(priv=5)\n");
        return xg_config_save_users();  /* 写入文件 */
    }

    char line[256];
    g_user_count = 0;
    memset(g_users, 0, sizeof(g_users));

    while (fgets(line, sizeof(line), fp) && g_user_count < XG_MAX_USERS) {
        int len = strlen(line);
        if (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) {
            line[--len] = '\0';
            if (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) line[--len] = '\0';
        }
        if (line[0] == '#' || line[0] == '\0') continue;

        /* 格式: username|privilege|active|password_hash */
        char *tok[4] = {0};
        int t = 0;
        char *p = line;
        while (*p && t < 4) {
            while (*p == '|') p++;
            tok[t++] = p;
            while (*p && *p != '|') p++;
            if (*p) *p++ = '\0';
        }
        if (t < 4 || !tok[0][0]) continue;

        xg_user_t *u = &g_users[g_user_count];
        strncpy(u->username, tok[0], sizeof(u->username) - 1);
        u->privilege = atoi(tok[1]);
        u->active = atoi(tok[2]);
        strncpy(u->password_hash, tok[3], sizeof(u->password_hash) - 1);
        g_user_count++;
    }
    fclose(fp);
    pthread_mutex_unlock(&g_user_mutex);
    printf("[Config] Loaded %d users\n", g_user_count);
    return 0;
}

/**
 * @brief 保存用户数据库
 */
int xg_config_save_users(void)
{
    pthread_mutex_lock(&g_user_mutex);

    FILE *fp = fopen(USER_FILE, "w");
    if (!fp) {
        pthread_mutex_unlock(&g_user_mutex);
        return -1;
    }

    fprintf(fp, "# username | privilege | active | password_hash\n");
    for (int i = 0; i < g_user_count; i++) {
        if (!g_users[i].active) continue;
        fprintf(fp, "%s|%d|%d|%s\n",
                g_users[i].username,
                g_users[i].privilege,
                g_users[i].active,
                g_users[i].password_hash);
    }
    fclose(fp);
    pthread_mutex_unlock(&g_user_mutex);
    return 0;
}

const xg_user_t* xg_config_find_user(const char *username)
{
    if (!username) return NULL;
    pthread_mutex_lock(&g_user_mutex);
    for (int i = 0; i < g_user_count; i++) {
        if (g_users[i].active && strcmp(g_users[i].username, username) == 0) {
            pthread_mutex_unlock(&g_user_mutex);
            return &g_users[i];
        }
    }
    pthread_mutex_unlock(&g_user_mutex);
    return NULL;
}

int xg_config_get_user_privilege(const char *username)
{
    const xg_user_t *u = xg_config_find_user(username);
    return u ? u->privilege : -1;
}

int xg_config_check_user(const char *username, const char *password)
{
    if (!username || !password) return -1;

    const xg_user_t *u = xg_config_find_user(username);
    if (!u || !u->active) return -1;

    if (password_verify(password, u->password_hash)) {
        return u->privilege;
    }
    return -1;
}

int xg_config_add_user(const char *username, const char *password, int privilege)
{
    if (!username || !password || privilege < 0 || privilege > 15) {
        return -1;
    }

    pthread_mutex_lock(&g_user_mutex);

    /* 检查是否已存在 */
    int found = -1;
    for (int i = 0; i < g_user_count; i++) {
        if (g_users[i].active && strcmp(g_users[i].username, username) == 0) {
            found = i;
            break;
        }
    }

    if (found >= 0) {
        /* 更新已存在用户 */
        password_hash(password, g_users[found].password_hash,
                      sizeof(g_users[found].password_hash));
        g_users[found].privilege = privilege;
        g_users[found].active = 1;
        pthread_mutex_unlock(&g_user_mutex);
        printf("[Config] Updated user: %s (priv=%d)\n", username, privilege);
        xg_config_save_users();
        return 0;
    }

    /* 新增 */
    if (g_user_count >= XG_MAX_USERS) {
        pthread_mutex_unlock(&g_user_mutex);
        return -1;
    }

    xg_user_t *u = &g_users[g_user_count];
    strncpy(u->username, username, sizeof(u->username) - 1);
    password_hash(password, u->password_hash, sizeof(u->password_hash));
    u->privilege = privilege;
    u->active = 1;
    g_user_count++;

    pthread_mutex_unlock(&g_user_mutex);
    printf("[Config] Added user: %s (priv=%d)\n", username, privilege);
    xg_config_save_users();
    return 0;
}

int xg_config_del_user(const char *username)
{
    if (!username) return -1;

    pthread_mutex_lock(&g_user_mutex);
    for (int i = 0; i < g_user_count; i++) {
        if (g_users[i].active && strcmp(g_users[i].username, username) == 0) {
            /* 不真正删除，只标记 inactive（保留用户记录位置）*/
            g_users[i].active = 0;
            pthread_mutex_unlock(&g_user_mutex);
            printf("[Config] Deleted user: %s\n", username);
            xg_config_save_users();
            return 0;
        }
    }
    pthread_mutex_unlock(&g_user_mutex);
    return -8;
}

int xg_config_reset_user(const char *username)
{
    if (!username) return -1;

    pthread_mutex_lock(&g_user_mutex);
    for (int i = 0; i < g_user_count; i++) {
        if (g_users[i].active && strcmp(g_users[i].username, username) == 0) {
            password_hash(username, g_users[i].password_hash,
                         sizeof(g_users[i].password_hash));
            pthread_mutex_unlock(&g_user_mutex);
            printf("[Config] Reset user: %s -> %s\n", username, username);
            xg_config_save_users();
            return 0;
        }
    }
    pthread_mutex_unlock(&g_user_mutex);
    return -1;
}
int xg_config_list_users(xg_user_t *users, int max)
{
    if (!users) return 0;
    pthread_mutex_lock(&g_user_mutex);
    int n = 0;
    for (int i = 0; i < g_user_count && n < max; i++) {
        if (g_users[i].active) {
            memcpy(&users[n], &g_users[i], sizeof(xg_user_t));
            n++;
        }
    }
    pthread_mutex_unlock(&g_user_mutex);
    return n;
}
