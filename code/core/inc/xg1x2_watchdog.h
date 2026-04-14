/**
 * @file xg1x2_watchdog.h
 * @brief 看门狗驱动接口
 */
#ifndef __XG1X2_WATCHDOG_H__
#define __XG1X2_WATCHDOG_H__

/**
 * @brief 初始化看门狗
 * @param timeout 超时时间（秒），超时未喂狗则系统复位
 * @return 0成功，-1失败
 */
int xg_watchdog_init(int timeout);

/**
 * @brief 关闭看门狗（正常退出时调用）
 */
void xg_watchdog_close(void);

/**
 * @brief 手动喂狗
 */
void xg_watchdog_feed(void);

#endif
