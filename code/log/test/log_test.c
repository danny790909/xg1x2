/**
 * @file log_test.c
 * @brief 日志模块测试程序
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "xg1x2_log.h"

int main(int argc, char *argv[])
{
    char buf[4096];
    
    printf("=== Log Module Test ===\n\n");
    
    /* 初始化日志模块 */
    printf("[1] Initialize log module...\n");
    xg_log_init();
    printf("OK\n\n");
    
    /* 写各类日志 */
    printf("[2] Write test logs...\n");
    xg_log(LOG_INFO, LOG_SRC_SYSTEM, "System started");
    xg_log(LOG_INFO, LOG_SRC_SWITCH, "Switched to port 1");
    xg_log(LOG_INFO, LOG_SRC_SWITCH, "Switched to port 2");
    xg_log(LOG_WARNING, LOG_SRC_ALARM, "High temperature warning: 65C");
    xg_log(LOG_ERR, LOG_SRC_CONFIG, "Configuration changed");
    printf("OK\n\n");
    
    /* 配置syslog目标 */
    printf("[3] Configure syslog targets...\n");
    xg_log_config_syslog(0, "192.168.5.200", 514);
    xg_log_config_syslog(1, "192.168.5.201", 514);
    xg_log_config_syslog(2, "192.168.5.202", 514);
    printf("OK\n\n");
    
    /* 读取日志 */
    printf("[4] Read logs (last 10 lines)...\n");
    xg_log_get(buf, sizeof(buf), 10);
    printf("%s\n", buf);
    
    /* 停止日志模块 */
    printf("[5] Stop log module...\n");
    xg_log_stop();
    printf("OK\n\n");
    
    printf("=== Test Complete ===\n");
    return 0;
}
