/**
 * @file xg1x2_snmp.h
 * @brief SNMP子代理头文件
 */

#ifndef _XG1X2_SNMP_H_
#define _XG1X2_SNMP_H_

#include <stdint.h>

/* SNMP版本 */
#define SNMP_V1   1
#define SNMP_V2C  2
#define SNMP_V3   3

/* Trap配置 */
#define MAX_TRAP_ADDRS  3
#define MAX_SYSLOG_ADDRS 3

/**
 * @brief 初始化SNMP子代理
 */
int xg_snmp_init(void);

/**
 * @brief 停止SNMP子代理
 */
void xg_snmp_stop(void);

/**
 * @brief 发送SNMP Trap
 * @param oid OID标识
 * @param value 值
 * @param is_alarm 1=报警, 0=恢复
 */
int xg_snmp_send_trap(const char *oid, const char *value, int is_alarm);

/**
 * @brief 光路切换Trap
 */
int xg_snmp_trap_switch(int port);

/**
 * @brief 获取光路状态
 */
int xg_snmp_get_switch_status(void);

/**
 * @brief 配置SNMP
 */
int xg_snmp_config_set_version(int version);
int xg_snmp_config_set_trap(int idx, const char *addr, int port);
int xg_snmp_config_set_community(const char *community);

#endif /* _XG1X2_SNMP_H_ */
