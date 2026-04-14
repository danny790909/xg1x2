/**
 * @file snmp_xgx.c
 * @brief XG1X2 OID 表 + 状态缓存 + UDS 通信 + FIFO 监听 + Trap 发送
 */
#include "snmp_xgx.h"
#include "xg1x2_uds.h"
#include "xg1x2_common.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <pthread.h>
#include <time.h>
#include <netinet/in.h>
#include <arpa/inet.h>


void send_trap(int value);

/* ================================================================
 * 设备状态缓存
 * ================================================================ */


xg_snmp_state_t g_xg = {
    .current_port  = 1,
    .model         = "OSW-BOX-1U-A",
    .serial        = "UNKNOWN",
    .sw_version    = "1.0.0",
    .switch_count  = 0,
    .dev_status    = 1,
    .uptime_sec    = 0,
};

/* ================================================================
 * UDS 通信（复用 libxg1x2_uds.a，与 CLI/core 完全一致）
 * ================================================================ */

/* 命令号（来自 xg1x2_common.h） */
#define XG_SNMP_CMD_DEV_INFO     XG_CMD_DEV_INFO      /* 3001 */
#define XG_SNMP_CMD_SWITCH_GET   XG_CMD_SWITCH_GET    /* 1002 */
#define XG_SNMP_CMD_SWITCH_SET   XG_CMD_SWITCH_SET    /* 1001 */
#define XG_SNMP_CMD_SYS_STATUS   XG_CMD_SYS_STATUS    /* 3002 */

#define FIFO_PATH  "/var/run/xg1x2/switch_event.fifo"

static xg_uds_client_t *g_uds_client = NULL;

int xg_snmp_uds_init(void)
{
    if (g_uds_client != NULL) return 0;

    g_uds_client = xg_uds_client_create(XG1X2_CORE_SOCK);
    if (!g_uds_client) {
        fprintf(stderr, "[SNMP] UDS client create failed\n");
        return -1;
    }

    if (xg_uds_client_connect(g_uds_client) < 0) {
        fprintf(stderr, "[SNMP] UDS connect failed\n");
        xg_uds_client_destroy(g_uds_client);
        g_uds_client = NULL;
        return -1;
    }

    return 0;
}

void xg_snmp_uds_close(void)
{
    if (g_uds_client) {
        xg_uds_client_destroy(g_uds_client);
        g_uds_client = NULL;
    }
}

/**
 * @brief 通过 UDS 发送命令并等待响应（带超时）
 */
static int uds_call(uint16_t cmd, const void *req_data, int req_len,
                    void *resp_data, int *resp_len)
{
    if (!g_uds_client) {
        if (xg_snmp_uds_init() < 0) return -1;
    }

    uint32_t rlen = (uint32_t)*resp_len;
    int ret = xg_uds_client_call(g_uds_client, cmd,
                                  req_data, (uint32_t)req_len,
                                  resp_data, &rlen, 5000);
    *resp_len = (int)rlen;
    return ret;
}

/* ================================================================
 * 状态刷新（从 core 获取）
 * ================================================================ */

void xg_snmp_refresh(void)
{
    if (g_xg.initialized && (time(NULL) - g_xg.last_refresh) < 2)
    {
        printf("[SNMP-DBG] last_refresh < 2\n");
        return;
    }
    if (xg_snmp_uds_init() < 0) {
        g_xg.initialized = 1;
        g_xg.last_refresh = time(NULL);
        printf("[SNMP-DBG] xg_snmp_uds_init < 0\n");
        return;
    }

    uint8_t buf[512];

    /* 获取设备信息（struct 方式解析） */
    int len = (int)sizeof(buf);
    int ret = uds_call(XG_SNMP_CMD_DEV_INFO, NULL, 0, buf, &len);
    printf("[SNMP-DBG] DEV_INFO: ret=%d len=%d\n", ret, len);
    if (ret == 0 && len > 0) {
        xg_device_info_t *info = (xg_device_info_t *)buf;
        strncpy(g_xg.model,      info->model,      sizeof(info->model));
        g_xg.model[sizeof(info->model) - 1] = '\0';
        strncpy(g_xg.serial,     info->serial,     sizeof(info->serial));
        g_xg.serial[sizeof(info->serial) - 1] = '\0';
        strncpy(g_xg.sw_version, info->sw_version, sizeof(info->sw_version));
        g_xg.sw_version[sizeof(info->sw_version) - 1] = '\0';
        g_xg.uptime_sec = (uint32_t)info->uptime;  /* uint64→uint32 */
        printf("[SNMP-DBG] DEV_INFO: model=%s serial=%s ver=%s\n",
               g_xg.model, g_xg.serial, g_xg.sw_version);
    }

    /* 获取光路状态（packed struct 方式解析） */
    len = (int)sizeof(buf);
    ret = uds_call(XG_SNMP_CMD_SWITCH_GET, NULL, 0, buf, &len);
    printf("[SNMP-DBG] SWITCH_GET: ret=%d len=%d\n", ret, len);
    if (ret == 0 && len >= 1) {
        xg_switch_status_t *sw = (xg_switch_status_t *)buf;
        g_xg.current_port = sw->current_port;
        printf("[SNMP-DBG] SWITCH_GET: port=%d\n", g_xg.current_port);
    }

    /* 获取系统状态（直接读首字节） */
    len = (int)sizeof(buf);
    ret = uds_call(XG_SNMP_CMD_SYS_STATUS, NULL, 0, buf, &len);
    printf("[SNMP-DBG] SYS_STATUS: ret=%d len=%d\n", ret, len);
    if (ret == 0 && len >= 1) {
        //g_xg.dev_status = (int)buf[0];
        g_xg.dev_status = 1;      
    }
    else {
        g_xg.dev_status = 3;
    }
    printf("[SNMP-DBG] SYS_STATUS: dev_status=%d\n", g_xg.dev_status);

    g_xg.last_refresh = time(NULL);
    g_xg.initialized = 1;
}

/* ================================================================
 * GET 值
 * ================================================================ */

int xg_snmp_get_port(void)
{
    xg_snmp_refresh();
    return g_xg.current_port;
}

int xg_snmp_get_dev_status(void)
{
    xg_snmp_refresh();
    return (g_xg.dev_status == 1) ? 1 : 3;
}

int xg_snmp_dev_status_ok(void)
{
    return g_xg.initialized ? 1 : 0;
}

const char *xg_snmp_get_model(void)
{
    xg_snmp_refresh();
    return g_xg.model;
}

const char *xg_snmp_get_serial(void)
{
    xg_snmp_refresh();
    return g_xg.serial;
}

const char *xg_snmp_get_version(void)
{
    xg_snmp_refresh();
    return g_xg.sw_version;
}

uint32_t xg_snmp_get_switch_count(void)
{
    return g_xg.switch_count;
}

uint32_t xg_snmp_get_uptime(void)
{
    xg_snmp_refresh();
    return g_xg.uptime_sec;
}

/* ================================================================
 * SET 操作
 * ================================================================ */

int xg_snmp_set_port(int port)
{
    if (port != 1 && port != 2) return -1;

    if (xg_snmp_uds_init() < 0) return -1;

    uint8_t req = (uint8_t)port;
    uint8_t rbuf[64];
    int rlen = (int)sizeof(rbuf);
    if (uds_call(XG_SNMP_CMD_SWITCH_SET, &req, 1, rbuf, &rlen) == 0) {
        g_xg.current_port = port;
        g_xg.switch_count++;
        return 0;
    }
    return -1;
}

void xg_snmp_inc_switch_count(void)
{
    g_xg.switch_count++;
}


/* Trap 发送线程引用的 socket fd（由 xg1x2_snmp.c 定义） */
extern int g_snmp_sock;

/* SNMP 版本（snmp_core.h 已定义，此处也声明以防未包含） */
#ifndef SNMP_VERSION_V1
#define SNMP_VERSION_V1   0
#endif
#ifndef SNMP_VERSION_V2C
#define SNMP_VERSION_V2C 1
#endif

/* ================================================================
 * Trap 线程（只读监听 FIFO，不创建）
 * ================================================================ */



static pthread_t g_trap_tid;
static volatile int g_trap_running = 1;


void *trap_thread(void *arg)
{
    (void)arg;
    int fd = -1;

    /* 等待 FIFO 出现（由 xg1x2_core 创建） */
    while (g_trap_running) {
        if (access(FIFO_PATH, F_OK) == 0) {
            fd = open(FIFO_PATH, O_RDONLY);
            if (fd >= 0) {
                printf("[SNMP-TRAP] FIFO opened, listening on %s\n", FIFO_PATH);
                break;
            }
        }
        sleep(1);
    }
    if (!g_trap_running || fd < 0) return NULL;

    /* 主读取循环（阻塞读，有数据就处理，无数据就等待） */
    char buf[256];
    while (g_trap_running) {
        memset(buf, 0, sizeof(buf));
        ssize_t n = read(fd, buf, sizeof(buf) - 1);
        if (n <= 0) {
            /* read 返回 0 表示写端关闭（非正常情况），或出错 */
            close(fd);
            fd = -1;
            sleep(1);
            while (g_trap_running) {
                if (access(FIFO_PATH, F_OK) == 0) {
                    fd = open(FIFO_PATH, O_RDONLY);
                    if (fd >= 0) break;
                }
                sleep(1);
            }
            if (!g_trap_running || fd < 0) break;
            printf("[SNMP-TRAP] FIFO reconnected\n");
            continue;
        }
        buf[n] = '\0';

        /* 去除换行 */
        char *p = buf + n - 1;
        while (p >= buf && (*p == '\n' || *p == '\r')) *p-- = '\0';

        if (buf[0] != '\0')
            printf("[SNMP-TRAP] Event: %s\n", buf);

        int trap_idx = 0;
        if (strncmp(buf, "switch:", 7) == 0) {
            int port = atoi(buf + 7);
            trap_idx = (port == 1) ? 1 : 2;
            send_trap(trap_idx);
        } else if (strncmp(buf, "poweron", 7) == 0) {
            trap_idx = 5;
            send_trap(trap_idx);
        }
    }

    if (fd >= 0) close(fd);
    printf("[SNMP-TRAP] Thread exited\n");
    return NULL;
}

void trap_thread_start(void)
{
    g_trap_running = 1;
    int ret = pthread_create(&g_trap_tid, NULL, trap_thread, NULL);
    if (ret != 0) {
        fprintf(stderr, "[SNMP-TRAP] pthread_create failed: %s\n", strerror(ret));
        g_trap_running = 0;
    } else {
        pthread_detach(g_trap_tid);
    }
}

void trap_thread_stop(void)
{
    g_trap_running = 0;
}

/* ================================================================
 * 全局配置
 * ================================================================ */

snmp_config_t g_snmp_cfg = {
    .snmp_port    = 161,
    .snmp_version = 1,   /* v2c */
    .community    = "public",
    .trap_count   = 0,
};



/* ================================================================
 * 配置加载
 * ================================================================ */

static int cfg_find_key(const char *buf, const char *key, char *out, int out_len)
{
    const char *p = strstr(buf, key);
    if (!p) return -1;
    p = strchr(p, ':');
    if (!p) return -1;
    p++;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '"') p++;
    int n = 0;
    while (*p && *p != '"' && *p != '\n' && *p != ',' && n < out_len - 1) {
        out[n++] = *p++;
    }
    out[n] = '\0';
    return 0;
}

int xg_snmp_load_config(const char *path)
{
    static char buf[4096];
    FILE *fp = fopen(path, "r");
    if (!fp) {
        fprintf(stderr, "[SNMP-CFG] open %s failed: %s (using defaults)\n",
                path, strerror(errno));
        return -1;
    }
    int n = (int)fread(buf, 1, sizeof(buf) - 1, fp);
    fclose(fp);
    if (n <= 0) return -1;
    buf[n] = '\0';

    char tmp[128];

    /* snmp_port */
    if (cfg_find_key(buf, "snmp_port", tmp, sizeof(tmp)) == 0) {
        int v = atoi(tmp);
        if (v > 0 && v < 65536) g_snmp_cfg.snmp_port = v;
    }

    /* snmp_version */
    if (cfg_find_key(buf, "snmp_version", tmp, sizeof(tmp)) == 0) {
        if (strstr(tmp, "v1") || strstr(tmp, "1")) g_snmp_cfg.snmp_version = 0;
        else g_snmp_cfg.snmp_version = 1;
    }

    /* snmp_community */
    if (cfg_find_key(buf, "snmp_community", tmp, sizeof(tmp)) == 0) {
        strncpy(g_snmp_cfg.community, tmp, sizeof(g_snmp_cfg.community) - 1);
        g_snmp_cfg.community[sizeof(g_snmp_cfg.community) - 1] = '\0';
    }

    /* snmp_trap_port（兼容CLI写入的port=） */
    if (cfg_find_key(buf, "snmp_trap_port", tmp, sizeof(tmp)) == 0) {
        int v = atoi(tmp);
        if (v > 0 && v < 65536) {
            for (int i = 0; i < 3; i++) g_snmp_cfg.trap_ports[i] = v;
        }
    }

    /* snmp_trap_addrs: 优先读新格式 snmp_trap_addr1/2/3 */
    for (int idx = 0; idx < 3; idx++) {
        char key[32];
        snprintf(key, sizeof(key), "snmp_trap_addr%d", idx + 1);
        if (cfg_find_key(buf, key, tmp, sizeof(tmp)) == 0 && tmp[0] != '\0') {
            strncpy(g_snmp_cfg.trap_addrs[idx], tmp, sizeof(g_snmp_cfg.trap_addrs[0]) - 1);
            g_snmp_cfg.trap_addrs[idx][sizeof(g_snmp_cfg.trap_addrs[0]) - 1] = '\0';
            g_snmp_cfg.trap_count = idx + 1;
        }
    }


    printf("[SNMP-CFG] Loaded from %s:\n", path);
    printf("  snmp_port=%d version=%s community=%s\n",
           g_snmp_cfg.snmp_port,
           g_snmp_cfg.snmp_version == 1 ? "v2c" : "v1",
           g_snmp_cfg.community);
    printf("  trap_addrs=%d\n", g_snmp_cfg.trap_count);
    for (int i = 0; i < g_snmp_cfg.trap_count; i++) {
        printf("    [%d] %s:%d\n", i,
               g_snmp_cfg.trap_addrs[i], g_snmp_cfg.trap_ports[i]);
    }
    return 0;
}

int xg_snmp_load_trap_config(const char *path)
{
    FILE *tfp = fopen(path, "r");
    if (tfp) {
        printf("[SNMP-Trap] Loaded from %s:\n", path);
        char line[128];
        char trap_host[64] = {0};
        int trap_port = 162;
        int trap_enabled = 0;
        while (fgets(line, sizeof(line), tfp)) {
            if (strncmp(line, "host=", 5) == 0) {
                strncpy(trap_host, line + 5, sizeof(trap_host) - 1);
                trap_host[strcspn(trap_host, "\r\n")] = '\0';
            } else if (strncmp(line, "port=", 5) == 0) {
                trap_port = atoi(line + 5);
            } else if (strncmp(line, "enabled=", 8) == 0) {
                trap_enabled = (line[8] == '1');
            }
        }
        fclose(tfp);
        strncpy(g_snmp_cfg.trap_addrs[0], trap_host, sizeof(g_snmp_cfg.trap_addrs[0]) - 1);
        g_snmp_cfg.trap_addrs[0][sizeof(g_snmp_cfg.trap_addrs[0]) - 1] = '\0';
        g_snmp_cfg.trap_count = 1;
        g_snmp_cfg.trap_ports[0] = trap_port;
        printf("  trap_addrs=%d\n", g_snmp_cfg.trap_count);
        for (int i = 0; i < g_snmp_cfg.trap_count; i++) {
            printf("    [%d] %s:%d\n", i,
                g_snmp_cfg.trap_addrs[i], g_snmp_cfg.trap_ports[i]);
        }        
    }
    return 0;
}

