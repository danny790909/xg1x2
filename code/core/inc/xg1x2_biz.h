/**
 * @file xg1x2_biz.h
 * @brief 业务层头文件
 *
 * 封装 core 对外的业务接口，供 CLI/GUI 等调用。
 */

#ifndef _XG1X2_BIZ_H_
#define _XG1X2_BIZ_H_

#include "../inc/xg1x2_common.h"
#include "../inc/xg1x2_ntp.h"

/**
 * @brief 光路切换
 * @param port 目标端口（1 或 2）
 * @return 0 成功，< 0 失败
 */
int xg_biz_switch_set(int port);

/**
 * @brief 获取当前光路端口
 * @return 当前端口号（1 或 2），< 0 表示异常
 */
int xg_biz_switch_get(void);

/**
 * @brief 获取系统状态
 */
int xg_biz_get_sys_status(xg_sys_status_t *status);

/**
 * @brief 获取设备信息
 */
int xg_biz_get_dev_info(xg_device_info_t *info);

/**
 * @brief 配置项写入
 */
int xg_biz_config_set(const char *key, const char *value);

/**
 * @brief 配置项读取
 */
int xg_biz_config_get(const char *key, char *value, int len);

/**
 * @brief 重启设备
 */
int xg_biz_reboot(void);

/**
 * @brief 恢复出厂设置
 */
int xg_biz_restore(void);

/**
 * @brief 获取日志
 */
int xg_biz_get_log(char *log_buf, int max_len, int page);

/**
 * @brief NTP 同步
 */
int xg_biz_ntp_sync(void);

/**
 * @brief 获取 NTP 状态
 */
int xg_biz_ntp_get_info(xg_ntp_info_t *info);

/**
 * @brief 设置 NTP 服务器
 */
int xg_biz_ntp_set_server(const char *server);

/**
 * @brief 设置时区
 */
int xg_biz_ntp_set_timezone(const char *tz);

/**
 * @brief 启用/禁用 NTP
 */
int xg_biz_ntp_enable(int enable);

#endif /* _XG1X2_BIZ_H_ */
