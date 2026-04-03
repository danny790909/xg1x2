/**
 * @file xg1x2_log.h
 * @brief 日志管理头文件
 */

#ifndef _XG1X2_LOG_H_
#define _XG1X2_LOG_H_

#include <stdint.h>

/* 日志配置 */
#define MAX_LOG_LINES   1200
#define LOG_PAGE_SIZE   10

/* 日志级别（兼容syslog）*/
#define LOG_EMERG   0
#define LOG_ALERT   1
#define LOG_CRIT    2
#define LOG_ERR     3
#define LOG_WARNING 4
#define LOG_NOTICE  5
#define LOG_INFO    6
#define LOG_DEBUG   7

/* 日志源 */
#define LOG_SRC_SYSTEM   1
#define LOG_SRC_SWITCH  2
#define LOG_SRC_CONFIG  3
#define LOG_SRC_ALARM   4
#define LOG_SRC_CLI     5

#define MAX_SYSLOG_TARGETS 3

/**
 * @brief 初始化日志模块
 */
int xg_log_init(void);

/**
 * @brief 停止日志模块
 */
void xg_log_stop(void);

/**
 * @brief 写日志
 */
void xg_log(int level, int source, const char *fmt, ...);

/**
 * @brief 配置syslog目标
 */
int xg_log_config_syslog(int idx, const char *addr, int port);

/**
 * @brief 获取日志
 * @param buf 输出缓冲区
 * @param max_len 缓冲区最大长度
 * @param page 页码（1-based，1=最新页，每页10行）
 */
int xg_log_get(char *buf, int max_len, int page);

/**
 * @brief 清除日志
 */
int xg_log_clear(void);

#endif /* _XG1X2_LOG_H_ */
