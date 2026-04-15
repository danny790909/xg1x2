/*
 * xg1x2_vlan.c - VLAN (802.1Q) 实现
 *
 * 功能：
 *   - VLAN 创建/删除/修改
 *   - 端口 VLAN 成员配置 (Access/Trunk/Hybrid)
 *   - PVID (端口默认 VLAN) 设置
 *   - 与 Linux 网络栈对接 (ip link commands)
 *
 * x86 模拟模式：仅存储配置，不实际操作网络接口
 * ARM 真实模式：通过 ioctl 或 ip link 命令操作 VLAN
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>
#include <pthread.h>
#include <errno.h>

#include "xg1x2_common.h"
#include "xg1x2_config.h"
#include "xg1x2_log.h"

/*==============================================
 * 全局变量
 *==============================================*/

static xg_vlan_config_t    g_vlan;
static pthread_mutex_t      g_vlan_mutex = PTHREAD_MUTEX_INITIALIZER;
static int                  g_vlan_initialized = 0;

#define VLAN_CFG_FILE  XG1X2_CONFIG_DIR "/vlan.json"

/*==============================================
 * 前向声明
 *==============================================*/
static int xg_vlan_load_unlocked(void);
int xg_vlan_apply(void);  /* 前向声明：ARM 模式在文件后方定义 */

/*==============================================
 * 初始化
 *==============================================*/

void xg_vlan_init(void)
{
    pthread_mutex_lock(&g_vlan_mutex);
    if (g_vlan_initialized) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return;
    }

    memset(&g_vlan, 0, sizeof(g_vlan));
    g_vlan.enabled   = 1;
    g_vlan.port_mode = 0;  /* Hybrid 模式 (默认) */
    g_vlan.mgmt_vid  = 1;  /* 管理端口默认在 VLAN 1 */
    g_vlan.num_vlans = 0;

    /* 默认创建 VLAN 1 (未标记) */
    g_vlan.entries[0].vid    = 1;
    snprintf(g_vlan.entries[0].name, sizeof(g_vlan.entries[0].name), "default");
    g_vlan.entries[0].port_mask    = 0x07; /* mgmt0 + port1 + port2 均为成员 */
    g_vlan.entries[0].tagged_mask   = 0x00; /* 全部 Untagged */
    g_vlan.entries[0].pvid         = 1;
    g_vlan.entries[0].active      = 1;
    g_vlan.num_vlans = 1;

    /* 从文件加载已保存的配置（不使用锁，已持有） */
    if (xg_vlan_load_unlocked() != XG_OK) {
        /* 文件不存在，写入默认 VLAN 配置 */
        FILE *fp = fopen(VLAN_CFG_FILE, "w");
        if (fp) {
            fprintf(fp, "{\n");
            fprintf(fp, "  \"enabled\": %d,\n", g_vlan.enabled);
            fprintf(fp, "  \"port_mode\": %d,\n", g_vlan.port_mode);
            fprintf(fp, "  \"mgmt_vid\": %d,\n", g_vlan.mgmt_vid);
            fprintf(fp, "  \"num_vlans\": %d,\n", g_vlan.num_vlans);
            fprintf(fp, "  \"entries\": [\n");
            for (int i = 0; i < g_vlan.num_vlans; i++) {
                xg_vlan_entry_t *e = &g_vlan.entries[i];
                fprintf(fp, "    {\"vid\":%d,\"name\":\"%s\",\"port_mask\":%d,"
                        "\"tagged_mask\":%d,\"pvid\":%d,\"active\":%d}%s\n",
                        e->vid, e->name, e->port_mask,
                        e->tagged_mask, e->pvid, e->active,
                        (i < g_vlan.num_vlans - 1) ? "," : "");
            }
            fprintf(fp, "  ]\n}\n");
            fclose(fp);
            printf("[VLAN] Created default %s\n", VLAN_CFG_FILE);
        }
    }

    g_vlan_initialized = 1;
    pthread_mutex_unlock(&g_vlan_mutex);
}

/*==============================================
 * 持久化
 *==============================================*/

int xg_vlan_save(void)
{
    pthread_mutex_lock(&g_vlan_mutex);

    FILE *fp = fopen(VLAN_CFG_FILE, "w");
    if (!fp) {
        xg_log(XG_LOG_ERROR, LOG_SOURCE_CONFIG, "Failed to save VLAN config: %s",
               strerror(errno));
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR;
    }

    fprintf(fp, "{\n");
    fprintf(fp, "  \"enabled\": %d,\n",    g_vlan.enabled);
    fprintf(fp, "  \"port_mode\": %d,\n",  g_vlan.port_mode);
    fprintf(fp, "  \"mgmt_vid\": %d,\n",   g_vlan.mgmt_vid);
    fprintf(fp, "  \"num_vlans\": %d,\n",  g_vlan.num_vlans);
    fprintf(fp, "  \"entries\": [\n");

    for (int i = 0; i < g_vlan.num_vlans; i++) {
        xg_vlan_entry_t *e = &g_vlan.entries[i];
        fprintf(fp, "    {\"vid\":%d,\"name\":\"%s\",\"port_mask\":%d,",
                e->vid, e->name, e->port_mask);
        fprintf(fp, "\"tagged_mask\":%d,\"pvid\":%d,\"active\":%d}%s\n",
                e->tagged_mask, e->pvid, e->active,
                (i < g_vlan.num_vlans - 1) ? "," : "");
    }

    fprintf(fp, "  ]\n}\n");
    fclose(fp);

    pthread_mutex_unlock(&g_vlan_mutex);

    /* 保存后立即应用到系统（创建/删除 VLAN 接口）*/
    xg_vlan_apply();

    xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "VLAN config saved and applied");
    return XG_OK;
}

/* xg_vlan_load_unlocked: 不加锁（调用者持有 g_vlan_mutex 时使用） */
static int xg_vlan_load_unlocked(void)
{
    FILE *fp = fopen(VLAN_CFG_FILE, "r");
    if (!fp) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR;  /* 文件不存在，正常现象 */
    }

    char content[4096];
    size_t r = fread(content, 1, sizeof(content) - 1, fp);
    fclose(fp);
    if (r == 0) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR;
    }
    content[r] = '\0';

    /* 简单文本解析 */
    char *p = content;

    #define EXTRACT_INT(field) do { \
        char *_pp = strstr(p, "\"" #field "\""); \
        if (_pp) { \
            char *_q = strchr(_pp, ':'); \
            if (_q) { g_vlan.field = atoi(_q + 1); p = _q; } \
        } \
    } while(0)

    EXTRACT_INT(enabled);
    EXTRACT_INT(port_mode);
    EXTRACT_INT(mgmt_vid);
    EXTRACT_INT(num_vlans);

    /* 解析 entries */
    char *ep = strstr(content, "\"entries\"");
    if (ep) {
        int count = 0;
        char *entry_p = ep;
        while (count < XG_VLAN_MAX_ENTRIES) {
            char *next_e = strchr(entry_p, '{');
            if (!next_e) break;
            char *end_e  = strchr(next_e, '}');
            if (!end_e) break;

            xg_vlan_entry_t e = {0};
            char seg[256];
            int seg_len = (end_e - next_e + 1 > 255) ? 255 : (int)(end_e - next_e + 1);
            memcpy(seg, next_e, seg_len);
            seg[seg_len] = '\0';

            char *vp = seg;
            #define VLAN_EXTRACT(field, var) do { \
                char *_ff = strstr(vp, "\"" #field "\""); \
                if (_ff) { \
                    char *_fv = strchr(_ff, ':'); \
                    if (_fv) { var = atoi(_fv + 1); } \
                } \
            } while(0)
            #define VLAN_EXTRACT_STR(field, var, len) do { \
                char *_ff = strstr(vp, "\"" #field "\""); \
                if (_ff) { \
                    char *_fv = strchr(_ff, ':'); \
                    if (_fv) { \
                        char *_fs = strchr(_fv + 1, '\"'); \
                        if (_fs) { \
                            char *_fe = strchr(_fs + 1, '\"'); \
                            if (_fe && _fe > _fs + 1) { \
                                int _ll = (_fe - _fs - 1); \
                                if (_ll > len - 1) _ll = len - 1; \
                                memcpy(var, _fs + 1, _ll); \
                            } \
                        } \
                    } \
                } \
            } while(0)

            VLAN_EXTRACT(vid,      e.vid);
            VLAN_EXTRACT_STR(name,  e.name, sizeof(e.name));
            VLAN_EXTRACT(port_mask,  e.port_mask);
            VLAN_EXTRACT(tagged_mask, e.tagged_mask);
            VLAN_EXTRACT(pvid,      e.pvid);
            VLAN_EXTRACT(active,   e.active);

            if (e.vid > 0 && e.vid <= XG_VLAN_MAX_ID) {
                g_vlan.entries[count++] = e;
            }

            entry_p = end_e + 1;
        }
        g_vlan.num_vlans = count;
    }

    return XG_OK;
}

/* xg_vlan_load: 公共接口，加锁后调用 unlocked 版本 */
int xg_vlan_load(void)
{
    pthread_mutex_lock(&g_vlan_mutex);
    int ret = xg_vlan_load_unlocked();
    pthread_mutex_unlock(&g_vlan_mutex);
    return ret;
}

/*==============================================
 * 查询
 *==============================================*/

xg_vlan_config_t *xg_vlan_get_config(void)
{
    return &g_vlan;
}

/* 根据 VID 查找 VLAN */
xg_vlan_entry_t *xg_vlan_find(uint8_t vid)
{
    for (int i = 0; i < g_vlan.num_vlans; i++) {
        if (g_vlan.entries[i].vid == vid && g_vlan.entries[i].active)
            return &g_vlan.entries[i];
    }
    return NULL;
}

/*==============================================
 * 添加/删除 VLAN
 *==============================================*/

int xg_vlan_create(uint8_t vid, const char *name)
{
    pthread_mutex_lock(&g_vlan_mutex);

    if (vid == 0 || vid > XG_VLAN_MAX_ID) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR_INVALID_PARAM;
    }
    if (xg_vlan_find(vid)) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR_ALREADY_EXISTS;  /* VID 已存在 */
    }
    if (g_vlan.num_vlans >= XG_VLAN_MAX_ENTRIES) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR_NO_MEMORY;
    }

    xg_vlan_entry_t *e = &g_vlan.entries[g_vlan.num_vlans];
    memset(e, 0, sizeof(*e));
    e->vid   = vid;
    e->pvid  = vid;
    e->active = 1;
    if (name && name[0]) {
        strncpy(e->name, name, sizeof(e->name) - 1);
    } else {
        snprintf(e->name, sizeof(e->name), "VLAN%d", vid);
    }

    g_vlan.num_vlans++;
    pthread_mutex_unlock(&g_vlan_mutex);

    xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "VLAN %d (%s) created", vid, e->name);
    return XG_OK;
}

int xg_vlan_delete(uint8_t vid)
{
    pthread_mutex_lock(&g_vlan_mutex);

    if (vid == 1) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR_OP_NOT_ALLOWED;  /* 不能删除默认 VLAN 1 */
    }

    int found = -1;
    for (int i = 0; i < g_vlan.num_vlans; i++) {
        if (g_vlan.entries[i].vid == vid) {
            found = i;
            break;
        }
    }

    if (found < 0) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR_NOT_FOUND;
    }

    /* 移除该条目，后面的向前移动 */
    for (int i = found; i < g_vlan.num_vlans - 1; i++) {
        g_vlan.entries[i] = g_vlan.entries[i + 1];
    }
    g_vlan.num_vlans--;

    pthread_mutex_unlock(&g_vlan_mutex);
    xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "VLAN %d deleted", vid);
    return XG_OK;
}

/*==============================================
 * 端口 VLAN 配置
 *==============================================*/

/*
 * 设置端口 VLAN 成员
 * port: 0=mgmt0, 1=port1, 2=port2
 * mode: 0=Hybrid, 1=Access(un-tagged only), 2=Trunk(tagged)
 * vid:  PVID (Access模式) 或允许的VLAN列表
 */
int xg_vlan_set_port(int port, uint8_t vid, uint8_t mode)
{
    pthread_mutex_lock(&g_vlan_mutex);

    if (port < 0 || port > 2) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR_INVALID_PARAM;
    }

    /* 更新所有 VLAN 中该端口的掩码 */
    for (int i = 0; i < g_vlan.num_vlans; i++) {
        xg_vlan_entry_t *e = &g_vlan.entries[i];
        if (mode == 1) {
            /* Access 模式：只属于 PVID VLAN，清除其他成员 */
            if (e->vid == vid) {
                e->port_mask   |= (1 << port);
                e->tagged_mask &= ~(1 << port);  /* 无-tagged */
            } else {
                e->port_mask   &= ~(1 << port);
                e->tagged_mask &= ~(1 << port);
            }
            e->pvid = vid;
        } else if (mode == 2) {
            /* Trunk 模式：允许所有 VLAN Tagged 通过 */
            e->port_mask   |= (1 << port);
            e->tagged_mask |= (1 << port);
            e->pvid = vid;  /* 默认 PVID */
        } else {
            /* Hybrid 模式：加入 VLAN，可选 Tagged/Untagged */
            if (e->vid == vid) {
                e->port_mask |= (1 << port);
                e->tagged_mask &= ~(1 << port); /* 默认为 Untagged */
            }
            e->pvid = vid;
        }
    }

    pthread_mutex_unlock(&g_vlan_mutex);
    xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG,
           "Port %d mode=%d PVID=%d configured", port, mode, vid);
    return XG_OK;
}

/*==============================================
 * Linux 网络栈对接 (ARM 真实模式)
 * 通过 ip link 命令操作 VLAN 接口
 *==============================================*/

#ifdef XG_ARCH_ARM

#include <unistd.h>
#include <sys/wait.h>

static int run_ip_cmd(const char *fmt, ...)
{
    char cmd[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(cmd, sizeof(cmd), fmt, args);
    va_end(args);

    xg_log(XG_LOG_DEBUG, LOG_SOURCE_CONFIG, "Running: %s", cmd);

    int status = system(cmd);
    if (status < 0) {
        xg_log(XG_LOG_ERROR, LOG_SOURCE_CONFIG, "Failed to run: %s", cmd);
        return XG_ERR;
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0)
        return XG_OK;
    return XG_ERR;
}

int xg_vlan_apply(void)
{
    if (!g_vlan.enabled)
        return XG_OK;

    pthread_mutex_lock(&g_vlan_mutex);

    /* 为每个非默认 VLAN 创建 Linux VLAN 接口 */
    for (int i = 1; i < g_vlan.num_vlans; i++) {
        xg_vlan_entry_t *e = &g_vlan.entries[i];
        if (!e->active) continue;

        char ifname[32] = "mgmt0";  /* 管理端口作为父接口 */
        char vlan_ifname[64];
        snprintf(vlan_ifname, sizeof(vlan_ifname), "%s.%d", ifname, e->vid);

        /* 检查接口是否已存在，避免重复创建产生 error log */
        char check_cmd[128];
        snprintf(check_cmd, sizeof(check_cmd), "ip link show %s > /dev/null 2>&1", vlan_ifname);
        if (system(check_cmd) != 0) {
            /* 接口不存在，创建并 UP */
            run_ip_cmd("ip link add link %s name %s type vlan id %d", ifname, vlan_ifname, e->vid);
            run_ip_cmd("ip link set %s up", vlan_ifname);
        } else {
            /* 接口已存在，只确保 UP */
            run_ip_cmd("ip link set %s up", vlan_ifname);
        }
    }

    pthread_mutex_unlock(&g_vlan_mutex);
    return XG_OK;
}

#else  /* x86 模拟模式 */

int xg_vlan_apply(void)
{
    /* x86 模式下不操作真实网络接口 */
    pthread_mutex_lock(&g_vlan_mutex);
    pthread_mutex_unlock(&g_vlan_mutex);
    return XG_OK;
}

#endif  /* XG_ARCH_ARM */

/*==============================================
 * 业务层接口
 *==============================================*/

int xg_biz_vlan_get(void *buf, int buf_len)
{
    if (!buf || buf_len < (int)sizeof(xg_vlan_config_t))
        return XG_ERR_NO_MEMORY;

    pthread_mutex_lock(&g_vlan_mutex);
    memcpy(buf, &g_vlan, sizeof(g_vlan));
    pthread_mutex_unlock(&g_vlan_mutex);

    return XG_OK;
}

int xg_biz_vlan_set(const void *data, int data_len)
{
    if (!data || data_len < 1)
        return XG_ERR_INVALID_PARAM;

    const char *action = (const char *)data;

    if (strncmp(action, "create:", 7) == 0) {
        uint8_t vid = (uint8_t)atoi(action + 7);
        return xg_vlan_create(vid, NULL);
    }
    if (strncmp(action, "delete:", 7) == 0) {
        uint8_t vid = atoi(action + 7);
        return xg_vlan_delete(vid);
    }
    if (strncmp(action, "port:", 5) == 0) {
        /* 格式: port:<port>:<vid>:<mode>  例: port:0:10:1 */
        int port, vid, mode;
        if (sscanf(action + 5, "%d:%d:%d", &port, &vid, &mode) == 3) {
            return xg_vlan_set_port(port, (uint8_t)vid, (uint8_t)mode);
        }
        return XG_ERR_INVALID_PARAM;
    }
    if (strncmp(action, "enable", 6) == 0) {
        pthread_mutex_lock(&g_vlan_mutex);
        g_vlan.enabled = 1;
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_OK;
    }
    if (strncmp(action, "disable", 7) == 0) {
        pthread_mutex_lock(&g_vlan_mutex);
        g_vlan.enabled = 0;
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_OK;
    }

    return XG_ERR_INVALID_PARAM;
}
