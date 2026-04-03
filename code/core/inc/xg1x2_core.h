/**
 * @file xg1x2_core.h
 * @brief 核心服务头文件
 */

#ifndef _XG1X2_CORE_H_
#define _XG1X2_CORE_H_

#include <stdint.h>
#include "xg1x2_common.h"

/* 信号处理 */
void xg_core_signal_init(void);

/* 业务逻辑处理 */
int xg_core_handle_cmd(uint16_t cmd, const void *in_data, uint32_t in_len,
                       void *out_data, uint32_t *out_len);

/* 光开关业务 */
int xg_biz_switch_set(int port);
int xg_biz_switch_get(void);

/* 系统状态 */
int xg_biz_get_sys_status(xg_sys_status_t *status);

/* 设备信息 */
int xg_biz_get_dev_info(xg_device_info_t *info);

/* 配置操作 */
int xg_biz_config_set(const char *key, const char *value);
int xg_biz_config_get(const char *key, char *value, int len);

/* 系统操作 */
int xg_biz_reboot(void);
int xg_biz_restore(void);

/* 日志操作 */
int xg_biz_get_log(char *log_buf, int max_len, int page);

#endif /* _XG1X2_CORE_H_ */
