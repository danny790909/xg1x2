/**
 * @file xg1x2_config.h
 * @brief 配置管理头文件
 */

#ifndef _XG1X2_CONFIG_H_
#define _XG1X2_CONFIG_H_

#include <stdint.h>
#include "xg1x2_common.h"

/* 全局配置状态（定义在 xg1x2_config.c）*/
extern xg_switch_status_t g_switch_status;

/* 默认配置 */
#define XG_DEFAULT_IP         "192.168.5.88"
#define XG_DEFAULT_NETMASK    "255.255.255.0"
#define XG_DEFAULT_GATEWAY    "192.168.5.1"
#define XG_DEFAULT_HOSTNAME   "Micas"
#define XG_DEFAULT_SSH        1       /* 默认开启SSH */
#define XG_DEFAULT_TELNET     0       /* 默认关闭Telnet */
#define XG_DEFAULT_LOG        1       /* 默认开启日志 */
#define XG_DEFAULT_SNMP_VER   "v2c"
#define XG_DEFAULT_TIMEZONE   "Asia/Tokyo"

/* ============================================
 * 本地用户账户（本地账户数据库）
 * ============================================ */
#define XG_MAX_USERS          8       /* 最多8个用户 */
#define XG_MAX_USERNAME_LEN   32
#define XG_MAX_PASSWORD_LEN   64

typedef struct {
    char    username[XG_MAX_USERNAME_LEN];
    char    password_hash[XG_MAX_PASSWORD_LEN]; /* SHA256 hash */
    int     privilege;                          /* 0~15 */
    int     active;                            /* 1=有效，0=已删除 */
} xg_user_t;

/**
 * @brief 验证用户名+密码
 * @param username 用户名
 * @param password 明文密码
 * @return 成功返回 privilege 级别（0~15），失败返回 -1
 */
int xg_config_check_user(const char *username, const char *password);

/**
 * @brief 添加或更新用户
 * @return 0 成功，-1 失败
 */
int xg_config_add_user(const char *username, const char *password, int privilege);

/**
 * @brief 删除用户
 * @return 0 成功，-1 用户不存在
 */
int xg_config_del_user(const char *username);
int xg_config_reset_user(const char *username);

/**
 * @brief 获取用户列表
 * @param users 输出缓冲区
 * @param max    最大用户数
 * @return 实际用户数
 */
int xg_config_list_users(xg_user_t *users, int max);

/**
 * @brief 根据用户名查用户
 */
const xg_user_t* xg_config_find_user(const char *username);

/**
 * @brief 获取用户的当前权限级别（用于 reset user 时保留权限）
 * @return 用户权限级别，失败返回 -1
 */
int xg_config_get_user_privilege(const char *username);

/**
 * @brief 加载用户数据库（从配置文件）
 */
int xg_config_load_users(void);

/**
 * @brief 保存用户数据库（到配置文件）
 */
int xg_config_save_users(void);

/**
 * @brief 加载配置
 * @return 0成功, 负值失败
 */
int xg_config_load(void);

/**
 * @brief 保存配置到内存
 * @return 0成功, 负值失败
 */
int xg_config_save(void);

/**
 * @brief 刷写配置到磁盘
 * @return 0成功, 负值失败
 */
int xg_config_flush(void);

/**
 * @brief 获取配置(内部使用)
 * @return 配置指针
 */
xg_device_config_t* xg_config_get(void);

/**
 * @brief 设置IP
 */
int xg_config_set_ip(const char *ip, const char *netmask, const char *gateway);

/**
 * @brief 设置主机名
 */
int xg_config_set_hostname(const char *hostname);
const char* xg_config_get_hostname(void);
int xg_config_set_prompt_name(const char *prompt_name);
const char* xg_config_get_prompt_name(void);
int xg_config_set_cli_passwd(const char *passwd);
const char* xg_config_get_cli_passwd(void);
extern pthread_mutex_t g_config_mutex;
extern xg_device_config_t g_config;

/**
 * @brief 设置SSH使能
 */
int xg_config_set_ssh(int enable);

/**
 * @brief 设置Telnet使能
 */
int xg_config_set_telnet(int enable);

/**
 * @brief 设置日志使能
 */
int xg_config_set_log(int enable);

/**
 * @brief 设置SNMP版本
 */
int xg_config_set_snmp_version(const char *version);

/**
 * @brief 设置SNMP Trap目标
 */
int xg_config_set_snmp_trap(int idx, const char *addr, int port);

/**
 * @brief 设置Syslog目标
 */
int xg_config_set_syslog(int idx, const char *addr, int port);

/**
 * @brief 设置时区
 */
int xg_config_set_timezone(const char *timezone);
/**
 * @brief 设置ntp_server
 */
int xg_config_set_ntpserver(const char *ntpserver);
/**
 * @brief 获取串口CLI设备路径
 */
const char* xg_config_get_serial_dev(void);

/**
 * @brief 恢复出厂设置
 */
int xg_config_restore(void);

/**
 * @brief 获取设备信息
 */
int xg_config_get_dev_info(xg_device_info_t *info);

/**
 * @brief 获取光路状态
 */
int xg_config_get_switch_status(xg_switch_status_t *status);
int xg_config_get_switch_port_saved(void);

/**
 * @brief 更新光路状态
 */
int xg_config_update_switch_status(int port);

/* ============================================
 * 密码管理
 * ============================================ */
/**
 * @brief 获取特权模式密码
 */
int xg_config_get_password(char *pwd, int pwd_len);

/**
 * @brief 设置特权模式密码
 */
int xg_config_set_password(const char *pwd);

/**
 * @brief 验证特权模式密码
 * @return XG_OK成功, XG_ERR_AUTH_FAILED失败
 */
int xg_config_check_password(const char *input_pwd);

/**
 * @brief 重置密码为默认
 */
int xg_config_reset_password(void);

#endif /* _XG1X2_CONFIG_H_ */
