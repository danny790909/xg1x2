/**
 * @file xg1x2_ntp.h
 * @brief NTP 时间同步模块头文件
 *
 * 功能：
 *   - 通过 chronyc makestep 触发系统 chronyd 立即同步
 *   - 支持设置时区（Asia/Tokyo 等）
 *   - chronyd 自身处理周期性同步和服务器选择
 */

#ifndef _XG1X2_NTP_H_
#define _XG1X2_NTP_H_

#include <stdint.h>

/**
 * @brief NTP 状态
 */
typedef enum {
    XG_NTP_STATE_IDLE     = 0,
    XG_NTP_STATE_SYNCING  = 1,
    XG_NTP_STATE_OK       = 2,
    XG_NTP_STATE_FAILED   = 3,
    XG_NTP_STATE_DISABLED = 4
} xg_ntp_state_t;

/**
 * @brief NTP 状态信息（供 CLI 显示）
 */
typedef struct {
    char        ntp_server[64];     /* ntp server */
    char        timezone[32];     /* 当前时区 */
    int         synced;          /* 是否已同步 */
    int         interval_sec;    /* Stratum（chronyc tracking） */
    int         last_offset_ms;  /* 上次时钟偏移（毫秒） */
    time_t      last_sync_time;  /* 上次同步时间（UTC epoch） */
    xg_ntp_state_t state;        /* 当前状态 */
} xg_ntp_info_t;

/**
 * @brief 初始化 NTP 模块（仅设置时区）
 * @param server        未使用（保留兼容）
 * @param timezone      时区
 * @param interval_sec  未使用（保留兼容）
 * @return 0 成功，负值失败
 */
int xg_ntp_init(const char *server, const char *timezone, int interval_sec);

/**
 * @brief 停止 NTP 模块
 */
void xg_ntp_stop(void);

/**
 * @brief 立即执行一次 NTP 同步（调用 chronyc makestep）
 * @return 0 成功，负值失败
 */
int xg_ntp_sync_once(void);

/**
 * @brief 设置时区
 * @param tz 时区字符串（如 "Asia/Tokyo"、"UTC"）
 * @return 0 成功，负值失败
 */
int xg_ntp_set_timezone(const char *tz);

/**
 * @brief 设置ntp server
 * @param tz 时区字符串（如 "pool.ntp.org"）
 * @return 0 成功，负值失败
 */
int xg_ntp_set_ntpserver(const char *ns);

/**
 * @brief 获取 NTP 状态信息
 * @param info 输出缓冲区
 */
void xg_ntp_get_info(xg_ntp_info_t *info);

#endif /* _XG1X2_NTP_H_ */
