/**
 * @file snmp_xgx.h
 * @brief XG1X2 OID + UDS + Trap 定义
 *
*/
#ifndef SNMP_XGX_H
#define SNMP_XGX_H

#include <stdint.h>
#include <time.h>
typedef struct {
    int current_port;
    char model[64];
    char serial[64];
    char sw_version[32];
    uint32_t switch_count;
    int dev_status;
    uint32_t uptime_sec;
    time_t last_refresh;
    int initialized;
} xg_snmp_state_t;

extern xg_snmp_state_t g_xg;


/* ===== 状态 ===== */
void   xg_snmp_refresh(void);
int    xg_snmp_get_port(void);
int    xg_snmp_get_dev_status(void);

/**
 * @brief 检查 core 是否正常运行（UDS 是否连接成功）
 * @return 1=core 正常，0=core 未运行
 */
int    xg_snmp_dev_status_ok(void);
const char *xg_snmp_get_model(void);
const char *xg_snmp_get_serial(void);
const char *xg_snmp_get_version(void);
uint32_t xg_snmp_get_switch_count(void);
uint32_t xg_snmp_get_uptime(void);
int    xg_snmp_set_port(int port);
void   xg_snmp_inc_switch_count(void);

/* ===== UDS ===== */
int  xg_snmp_uds_init(void);
void xg_snmp_uds_close(void);

/* ===== Trap ===== */
int  xg_snmp_get_trap_oid(int idx, uint32_t *oid_out);
void xg_snmp_send_trap_v2(int trap_idx);

/* ===== Trap 线程 ===== */
void trap_thread_start(void);
void trap_thread_stop(void);

/* ===== 配置 ===== */

/**
 * @brief 从 config.json 加载 SNMP 配置
 * @param path config.json 路径
 * @return 0=成功，-1=失败（失败时使用默认值）
 */
int xg_snmp_load_config(const char *path);
int xg_snmp_load_trap_config(const char *path);
/**
 * @brief 全局配置
 */
typedef struct {
    int    snmp_port;
    int    snmp_version;          /* 0=v1, 1=v2c */
    char   community[32];
    char   trap_addrs[3][64];
    int    trap_ports[3];
    int    trap_count;
} snmp_config_t;

extern snmp_config_t g_snmp_cfg;

#endif /* SNMP_XG_H */
