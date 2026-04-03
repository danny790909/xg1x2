/**
 * @file xg1x2_ntp.h
 * @brief NTP 时间同步模块头文件
 *
 * 功能：
 *   - 通过 NTP 协议与 NTP 服务器同步系统时间
 *   - 支持配置时区（Asia/Tokyo 等）
 *   - 后台线程定期同步（首次同步后每 10 分钟一次）
 */

#ifndef _XG1X2_NTP_H_
#define _XG1X2_NTP_H_

#include <stdint.h>

/**
 * @brief NTP 状态
 */
typedef enum {
    XG_NTP_STATE_IDLE      = 0,   /* 未启用 */
    XG_NTP_STATE_SYNCING    = 1,  /* 正在同步 */
    XG_NTP_STATE_OK        = 2,  /* 同步成功 */
    XG_NTP_STATE_FAILED    = 3,  /* 同步失败 */
    XG_NTP_STATE_DISABLED  = 4   /* 已禁用 */
} xg_ntp_state_t;

/**
 * @brief NTP 状态信息（供 CLI 显示）
 */
typedef struct {
    char        server[64];        /* NTP 服务器地址 */
    char        timezone[32];     /* 当前时区 */
    int         enabled;          /* 是否启用 */
    int         synced;           /* 是否已同步 */
    int         interval_sec;     /* 同步间隔（秒） */
    int         last_offset_ms;   /* 上次时钟偏移（毫秒） */
    time_t      last_sync_time;   /* 上次同步时间（UTC epoch） */
    int         retry_count;      /* 当前重试次数 */
    xg_ntp_state_t state;        /* 当前状态 */
} xg_ntp_info_t;

/**
 * @brief 初始化 NTP 模块
 * @param server NTP 服务器地址（可为空，使用配置默认值）
 * @param timezone 时区（可为空，使用配置默认值）
 * @return 0 成功，负值失败
 */
int xg_ntp_init(const char *server, const char *timezone, int interval_sec);

/**
 * @brief 停止 NTP 模块
 */
void xg_ntp_stop(void);

/**
 * @brief 立即执行一次 NTP 同步
 * @return 0 成功，负值失败
 */
int xg_ntp_sync_once(void);

/**
 * @brief 设置 NTP 服务器
 * @param server 服务器地址（域名或 IP）
 */
void xg_ntp_set_server(const char *server);

/**
 * @brief 设置时区
 * @param tz 时区字符串（如 "Asia/Tokyo"、"UTC"）
 * @return 0 成功，负值失败
 */
int xg_ntp_set_timezone(const char *tz);

/**
 * @brief 获取 NTP 状态信息
 * @param info 输出缓冲区
 */
void xg_ntp_get_info(xg_ntp_info_t *info);

/**
 * @brief 启用/禁用 NTP
 * @param enable 1=启用，0=禁用
 */
void xg_ntp_enable(int enable);
void xg_ntp_set_interval(int interval_sec);

#endif /* _XG1X2_NTP_H_ */
