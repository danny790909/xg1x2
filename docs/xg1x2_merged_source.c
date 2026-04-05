/* ============================================================
 * XG1X2 Optical Switch - Merged Source Code
 * Version: 1.0.1 (build 20260325)
 * Generated: 2026-03-25
 * ============================================================

/* ==================== HEADER FILES ==================== */

/* ---- core/inc/xg1x2_common.h ---- */
/**
 * @file xg1x2_common.h
 * @brief 项目通用头文件 - 包含宏定义、数据结构、UDS通信协议、错误码
 */

#ifndef _XG1X2_COMMON_H_
#define _XG1X2_COMMON_H_

#include <stdint.h>
#include <stddef.h>
#include <string.h>

/* ============================================
 * 编译架构检测
 * 通过 Makefile 传入 -DXG_ARCH_X86=1 或 -DXG_ARCH_ARM=1
 * ============================================ */
#ifndef XG_ARCH_DEFINED
    #if XG_ARCH_ARM
        #undef XG_ARCH_ARM
        #define XG_ARCH_ARM     1
        #undef XG_ARCH_X86
        #define XG_ARCH_X86     0
    #else
        #undef XG_ARCH_ARM
        #define XG_ARCH_ARM     0
        #undef XG_ARCH_X86
        #define XG_ARCH_X86     1
    #endif
    #define XG_ARCH_DEFINED   1
#endif

/* 模拟模式：x86=1，ARM=0 */
#if XG_ARCH_X86
    #undef XG_SIMULATE_MODE
    #define XG_SIMULATE_MODE  1
#else
    #undef XG_SIMULATE_MODE
    #define XG_SIMULATE_MODE  0
#endif

/* ============================================
 * 版本信息
 * ============================================ */
#define XG1X2_VERSION_MAJOR   1
#define XG1X2_VERSION_MINOR   0
#define XG_VERSION_PATCH      0
#define XG1X2_VERSION_BUILD  20260325
#define XG1X2_VERSION_STR    "1.0.1"
#define XG1X2_DEVICE_MODEL    "XG1X2-RM-1x2"
#define XG1X2_VENDOR          "深圳市一飞通讯技术有限公司"

/* ============================================
 * 路径定义（真实产品路径）
 * ============================================ */
/* UDS socket - 使用 /var/run（Linux标准）*/
#define XG1X2_RUN_DIR         "/var/run/xg1x2"
#define XG1X2_CORE_SOCK       "/var/run/xg1x2/xg1x2_core.sock"

/* 程序安装目录 */
#define XG1X2_BIN_DIR         "/usr/bin"

/* 配置/参数目录 - 真实产品使用 /mnt/UDISK/param */
#define XG1X2_CONFIG_DIR      "/mnt/UDISK/param"
#define XG1X2_CONFIG_FILE     "/mnt/UDISK/param/config.json"
#define XG1X2_PASSWD_FILE     "/mnt/UDISK/param/cli_passwd"
#define XG1X2_SWITCH_STATUS_FILE "/mnt/UDISK/param/switch_status.json"

/* 日志目录 - 真实产品使用 /mnt/UDISK/log */
#define XG1X2_LOG_DIR         "/mnt/UDISK/log"

/* 临时/升级目录 */
#define XG1X2_FW_DIR          "/mnt/UDISK/backup"
#define XG1X2_UPGRADE_DIR     "/mnt/UDISK/backup"

/* ============================================
 * 光开关定义（详细定义见 driver/inc/xg1x2_gpio.h）
 * ============================================ */

/* ============================================
 * 错误码定义
 * ============================================ */
#define XG_OK                 0
#define XG_ERR                -1
#define XG_ERR_INVALID_PARAM  -2
#define XG_ERR_NO_MEMORY      -3
#define XG_ERR_TIMEOUT        -4
#define XG_ERR_IO             -5
#define XG_ERR_NOT_SUPPORTED  -6
#define XG_ERR_PERMISSION     -7
#define XG_ERR_NOT_FOUND      -8
#define XG_ERR_BUSY           -9
#define XG_ERR_EXIST          -10
#define XG_ERR_ALREADY_EXISTS -10
#define XG_ERR_NOT_INITIALIZED -11
#define XG_ERR_AUTH_FAILED      -12
#define XG_ERR_OP_NOT_ALLOWED  -13

/* ============================================
 * UDS通信协议
 * ============================================ */
#define XG_MSG_TYPE_CMD       1
#define XG_MSG_TYPE_RSP       2
#define XG_MSG_TYPE_EVENT     3
#define XG_MSG_TYPE_GET       4
#define XG_MSG_TYPE_SET       5

/* 命令ID - 使用uint16_t，范围0-65535 */
#define XG_CMD_SWITCH_SET     1001
#define XG_CMD_SWITCH_GET     1002
#define XG_CMD_SWITCH_STATUS  1003  /* 返回完整光电开关状态（gpio引脚状态）*/
#define XG_CMD_CONFIG_GET     2001
#define XG_CMD_CONFIG_SET     2002
#define XG_CMD_CONFIG_SAVE    2003
#define XG_CMD_CONFIG_LOAD    2004
#define XG_CMD_CONFIG_RESET   2005
#define XG_CMD_VLAN_GET    5001
#define XG_CMD_VLAN_SET    5002
#define XG_CMD_DEV_INFO       3001
#define XG_CMD_SYS_STATUS     3002
#define XG_CMD_SYS_REBOOT     3003
#define XG_CMD_PING           3004
#define XG_CMD_TRACEROUTE     3005
#define XG_CMD_LOG_GET        4001
#define XG_CMD_FW_TRANSFER    9001
#define XG_CMD_FW_APPLY       9002
#define XG_CMD_FW_VERIFY      9003
#define XG_CMD_FW_CANCEL      9004
#define XG_CMD_FW_STATUS      9005
#define XG_CMD_SNMP_GET       6001
#define XG_CMD_SNMP_SET       6002
#define XG_CMD_PASSWORD_SET   7001
#define XG_CMD_PASSWORD_CHECK 7002
#define XG_CMD_NTP_SYNC       8001
#define XG_CMD_NTP_GET_INFO   8002
#define XG_CMD_USER_LOGIN     7011   /* username+password 登录验证 */
#define XG_CMD_USER_ADD       7012   /* 添加用户 */
#define XG_CMD_USER_DEL       7013   /* 删除用户 */
#define XG_CMD_USER_LIST      7014   /* 列出用户 */
#define XG_CMD_USER_RESET     7015   /* 重置用户密码 */

/* UDS消息头结构 */
typedef struct {
    uint32_t    magic;
    uint16_t    version;
    uint8_t     type;
    uint16_t    cmd;
    uint32_t    length;
    uint32_t    seq;
    uint32_t    reserved;
} __attribute__((packed)) xg_uds_header_t;

#define XG_UDS_MAGIC          0x58473158
#define XG_UDS_VERSION        1

/* ============================================
 * 设备配置结构
 * ============================================ */
typedef struct {
    char        ip[16];
    char        netmask[16];
    char        gateway[16];
    char        hostname[64];
    char        mac[18];
    char        serial[32];
    int         telnet_enabled;
    int         ssh_enabled;
    int         log_enabled;
    int         snmp_port;
    char        snmp_version[8];
    char        snmp_community[64];
    char        snmp_trap_addr[3][64];
    int         snmp_trap_port;
    char        syslog_addr[3][64];
    int         syslog_port;
    char        ntp_server[64];
    char        timezone[32];
    char        reserved[256];
} xg_device_config_t;

typedef struct {
    char        model[32];
    char        hw_version[16];
    char        sw_version[16];
    char        boot_version[16];
    char        serial[32];
    char        mac[18];
    char        manufacturer[64];
    uint64_t   uptime;
} xg_device_info_t;

typedef struct {
    float       cpu_usage;
    float       mem_usage;
    float       mem_total;
    float       mem_free;
    int         power_status;
    uint64_t   uptime;
} xg_sys_status_t;

typedef struct {
    int         current_port;
    int         switch_count;
    uint64_t   last_switch_time;
} xg_switch_status_t;

/* ============================================
 * 通用宏定义
 * ============================================ */
#define XG_ARRAY_SIZE(arr)    (sizeof(arr) / sizeof((arr)[0]))
#define XG_MIN(a, b)          ((a) < (b) ? (a) : (b))
#define XG_MAX(a, b)          ((a) > (b) ? (a) : (b))

/* 字符串安全复制（确保\0结尾）*/
#define XG_STRCPY(dst, src)   do { \
    strncpy((dst), (src), sizeof(dst) - 1); \
    (dst)[sizeof(dst) - 1] = '\0'; \
} while(0)

/* 日志级别（兼容syslog）*/
#define XG_LOG_EMERG   0
#define XG_LOG_ALERT   1
#define XG_LOG_CRIT    2
#define XG_LOG_ERROR   3
#define XG_LOG_WARN    4
#define XG_LOG_NOTICE  5
#define XG_LOG_INFO    6
#define XG_LOG_DEBUG   7

/* 日志源 */
#define LOG_SOURCE_CORE     0
#define LOG_SOURCE_SWITCH   1
#define LOG_SOURCE_CONFIG   2
#define LOG_SOURCE_ALARM    3
#define LOG_SOURCE_CLI      4
#define LOG_SOURCE_SYSTEM   5

/* ============================================
 * 函数声明
 * ============================================ */
const char* xg_strerror(int err);

/*==============================================
 * VLAN (802.1Q) 配置
 *==============================================*/

/* 单个 VLAN 的成员端口信息 */
typedef struct {
    uint8_t  vid;           /* VLAN ID (1~4094) */
    char     name[32];      /* VLAN 名称 */
    uint8_t  port_mask;     /* 位掩码: bit0=mgmt0, bit1=port1, bit2=port2 */
    uint8_t  tagged_mask;   /* Tagged 端口位掩码 (802.1Q trunk) */
    uint8_t  pvid;          /* 端口默认 VLAN (Untagged) */
    uint8_t  active;        /* 是否启用 */
} __attribute__((packed)) xg_vlan_entry_t;

#define XG_VLAN_MAX_ENTRIES  16   /* 最多 16 个 VLAN */
#define XG_VLAN_MAX_ID       4094  /* 802.1Q VLAN ID 范围 */

/* VLAN 全局配置 */
typedef struct {
    uint8_t  enabled;               /* VLAN 功能总开关 */
    uint8_t  port_mode;            /* 0=Hybrid, 1=Access, 2=Trunk */
    uint8_t  mgmt_vid;            /* 管理端口所属 VLAN ID */
    uint8_t  num_vlans;            /* 当前配置的 VLAN 数量 */
    xg_vlan_entry_t entries[XG_VLAN_MAX_ENTRIES];
} xg_vlan_config_t;

#endif /* _XG1X2_COMMON_H_ */


/* ---- core/inc/xg1x2_config.h ---- */
/**
 * @file xg1x2_config.h
 * @brief 配置管理头文件
 */

#ifndef _XG1X2_CONFIG_H_
#define _XG1X2_CONFIG_H_

#include <stdint.h>
#include "xg1x2_common.h"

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
 * @brief 设置NTP服务器
 */
int xg_config_set_ntp(const char *server);

/**
 * @brief 设置时区
 */
int xg_config_set_timezone(const char *timezone);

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

#include "xg1x2_path.h"

#endif /* _XG1X2_CONFIG_H_ */


/* ---- core/inc/xg1x2_core.h ---- */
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


/* ---- core/inc/xg1x2_ntp.h ---- */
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
int xg_ntp_init(const char *server, const char *timezone);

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

#endif /* _XG1X2_NTP_H_ */


/* ---- core/inc/xg1x2_path.h ---- */
/**
 * @file xg1x2_path.h
 * @brief XG1X2 系统路径常量定义
 *
 * 所有涉及目录/文件路径的地方统一在此修改，方便后续调整。
 * 各模块通过包含此头文件使用路径常量。
 *
 * 默认路径说明：
 *   - UDISK_ROOT      : UDISK 分区挂载点
 *   - CFG_DIR         : 配置文件目录  (UDISK_ROOT/param/)
 *   - LOG_DIR         : 日志文件目录  (UDISK_ROOT/log/)
 *   - RUN_DIR         : 运行时目录    (/var/run/xg1x2/)
 *   - UDS_SOCKET_PATH : Core UDS 通信 socket
 *
 * @note 若需修改挂载点，只需改 UDISK_ROOT 一处
 */

#ifndef _XG1X2_PATH_H_
#define _XG1X2_PATH_H_

/* ============================================
 * UDISK 分区挂载根目录（统一修改点）
 * ============================================ */
#define XG_UDISK_ROOT      "/mnt/UDISK"

/* ============================================
 * 配置文件目录
 * ============================================ */
#define XG_CFG_DIR         XG_UDISK_ROOT "/param"
#define XG_CONFIG_FILE     XG_CFG_DIR    "/config.json"
#define XG_SNMP_TRAP_CFG  XG_CFG_DIR    "/snmp_trap.cfg"

/* ============================================
 * 日志目录
 * ============================================ */
#define XG_LOG_DIR         XG_UDISK_ROOT "/log"

/* ============================================
 * 运行时目录（socket、pid 等）
 * ============================================ */
#define XG_RUN_DIR         "/var/run/xg1x2"
#define XG_UDS_SOCKET_PATH XG_RUN_DIR    "/xg1x2_core.sock"
#define XG_CORE_PID_FILE   XG_RUN_DIR    "/xg1x2_core.pid"
#define XG_SWITCH_FIFO     XG_RUN_DIR    "/switch_event.fifo"

#endif /* _XG1X2_PATH_H_ */


/* ---- core/inc/xg1x2_vlan.h ---- */
/* xg1x2_vlan.h - VLAN (802.1Q) 接口 */
#ifndef XG1X2_VLAN_H
#define XG1X2_VLAN_H

#include <stdint.h>
#include "xg1x2_common.h"

/*==============================================
 * 初始化
 *==============================================*/
void xg_vlan_init(void);

/*==============================================
 * 查询
 *==============================================*/
xg_vlan_config_t *xg_vlan_get_config(void);
xg_vlan_entry_t  *xg_vlan_find(uint8_t vid);

/*==============================================
 * 操作
 *==============================================*/
int xg_vlan_create(uint8_t vid, const char *name);
int xg_vlan_delete(uint8_t vid);
int xg_vlan_set_port(int port, uint8_t vid, uint8_t mode);  /* port: 0=mgmt0,1=port1,2=port2 */
int xg_vlan_apply(void);   /* 应用到 Linux 网络栈 (ARM) */

/*==============================================
 * 持久化
 *==============================================*/
int xg_vlan_save(void);
int xg_vlan_load(void);

/*==============================================
 * 业务层
 *==============================================*/
int xg_biz_vlan_get(void *buf, int buf_len);
int xg_biz_vlan_set(const void *data, int data_len);

#endif  /* XG1X2_VLAN_H */


/* ---- cli/common/inc/xg1x2_cli.h ---- */
/**
 * @file xg1x2_cli.h
 * @brief CLI通用库头文件
 */

#ifndef _XG1X2_CLI_H_
#define _XG1X2_CLI_H_

#include <stdint.h>

/* CLI连接类型 */
#define CLI_TYPE_SERIAL   1
#define CLI_TYPE_NET      2

/* CLI模式 */
#define CLI_MODE_USER       0
#define CLI_MODE_PRIV      1
#define CLI_MODE_CONFIG     2
#define CLI_MODE_CONFIG_IF  3  /* interface配置子模式 */

/* CLI上下文 */
typedef struct {
    int         type;
    int         fd;
    char        prompt[128];
    int         mode;
    int         priv_level;
    char        hostname[64];    /* 动态hostname */
    char        cli_user[32];    /* 当前登录用户 */
    char        if_name[32];     /* 当前interface名称（config-if模式）*/
} xg_cli_context_t;

/* UDS客户端（对core服务的连接） */
typedef struct xg_cli_uds_s {
    int                 sockfd;
    char                socket_path[256];
    uint32_t            seq;
} xg_cli_uds_t;

/* ============================================
 * CLI初始化与上下文
 * ============================================ */
/**
 * @brief 初始化CLI
 * @param ctx CLI上下文
 * @param type 连接类型
 * @param fd 文件描述符
 */
int xg_cli_init(xg_cli_context_t *ctx, int type, int fd);

/**
 * @brief 销毁CLI（关闭UDS连接）
 */
void xg_cli_deinit(xg_cli_context_t *ctx);

/**
 * @brief 设置提示符
 */
void xg_cli_set_prompt(xg_cli_context_t *ctx);

/**
 * @brief 获取提示符
 */
const char* xg_cli_get_prompt(xg_cli_context_t *ctx);

/**
 * @brief Cisco 风格本地账户登录
 */
int cli_do_login(xg_cli_context_t *ctx);
void cli_main_loop(xg_cli_context_t *ctx);

/**
 * @brief 从 CLI fd 读取一行到 ctx->input_buf
 * @return 读取的字节数，<= 0 表示失败
 */


/* ============================================
 * 模式切换
 * ============================================ */
/**
 * @brief 切换到特权模式（需要密码验证）
 * @return XG_OK成功, XG_ERR_AUTH_FAILED失败
 */
int xg_cli_privilege(xg_cli_context_t *ctx, const char *password);

/**
 * @brief 切换到配置模式
 */
int xg_cli_config(xg_cli_context_t *ctx);

/**
 * @brief 退出当前模式
 */
int xg_cli_exit(xg_cli_context_t *ctx);

/* ============================================
 * 命令执行
 * ============================================ */
/**
 * @brief 解析并执行命令
 * @return >=0成功, <0退出CLI
 */
int xg_cli_exec_cmd(xg_cli_context_t *ctx, const char *cmd);

/* ============================================
 * 底层通信
 * ============================================ */
xg_cli_uds_t* xg_cli_uds_create(const char *sock_path);
void xg_cli_uds_destroy(xg_cli_uds_t *c);
int xg_cli_uds_call(xg_cli_uds_t *c, uint16_t cmd,
                    const void *send_data, int send_len,
                    void *recv_data, int *recv_len, int timeout_ms);

#endif /* _XG1X2_CLI_H_ */


/* ---- lib/xg1x2_uds.h ---- */
/**
 * @file xg1x2_uds.h
 * @brief UDS通信库头文件
 */

#ifndef _XG1X2_UDS_H_
#define _XG1X2_UDS_H_

#include <stdint.h>

/* UDS 客户端 */
struct xg_uds_client_s {
    int                 sockfd;
    char                socket_path[256];
    struct sockaddr_un  addr;
    uint32_t            seq;
};
typedef struct xg_uds_client_s xg_uds_client_t;

/* UDS 服务器端 */
struct xg_uds_server_s {
    int                 sockfd;
    char                socket_path[256];
    struct sockaddr_un  addr;
};
typedef struct xg_uds_server_s xg_uds_server_t;

/* 客户端函数 */
xg_uds_client_t* xg_uds_client_create(const char *sock_path);
int xg_uds_client_connect(xg_uds_client_t *client);
void xg_uds_client_disconnect(xg_uds_client_t *client);
void xg_uds_client_destroy(xg_uds_client_t *client);
int xg_uds_client_send(xg_uds_client_t *client, uint8_t type, uint16_t cmd, 
                       const void *data, uint32_t data_len);
int xg_uds_client_recv(xg_uds_client_t *client, uint8_t *type, uint16_t *cmd,
                       void *data, uint32_t *data_len, int timeout_ms);
int xg_uds_client_call(xg_uds_client_t *client, uint16_t cmd, 
                       const void *send_data, uint32_t send_len,
                       void *recv_data, uint32_t *recv_len, int timeout_ms);

/* 服务器端函数 */
xg_uds_server_t* xg_uds_server_create(const char *sock_path);
int xg_uds_server_start(xg_uds_server_t *server, int backlog);
void xg_uds_server_stop(xg_uds_server_t *server);
void xg_uds_server_destroy(xg_uds_server_t *server);
int xg_uds_server_accept(xg_uds_server_t *server);

/* 接收/发送 */
int xg_uds_recv(int fd, uint8_t *type, uint16_t *cmd, void *data, uint32_t *data_len, int timeout_ms);
int xg_uds_send(int fd, uint8_t type, uint16_t cmd, const void *data, uint32_t data_len);

#endif /* _XG1X2_UDS_H_ */


/* ---- driver/inc/xg1x2_gpio.h ---- */
/**
 * @file xg1x2_gpio.h
 * @brief GPIO驱动头文件 - 光开关控制 + LED + 输入检测
 *
 * 引脚定义（全志 T113-i, GPIO bank PD）
 * PD0 = GPIO96, PD1 = GPIO97, PD2 = GPIO98, ...
 */

#ifndef _XG1X2_GPIO_H_
#define _XG1X2_GPIO_H_

#include <stdint.h>

/* ============================================
 * 引脚定义（与原理图对应）
 * ============================================ */

/* ---- 输入引脚（只读）---- */
#define GPIO_PD0              96   /* 输入：光路状态检测，低=光路1有效 */
#define GPIO_PD1              97   /* 输入：光路状态检测，低=光路2有效 */

/* ---- 输出引脚（只写）---- */
#define GPIO_PD2              98   /* 输出：控制切换到光路1（PD2低=切到1） */
#define GPIO_PD3              99   /* 输出：控制切换到光路2（PD3低=切到2） */
#define GPIO_PD20            116   /* 输出：系统运行指示灯（呼吸灯） */
#define GPIO_PD21            117   /* 输出：1路灯状态（跟随PD0：低=亮） */
#define GPIO_PD22            118   /* 输出：2路灯状态（跟随PD1：低=亮） */

/* ---- 逻辑引脚索引（用于数组管理）---- */
#define IDX_PD0               0
#define IDX_PD1               1
#define IDX_PD2               2
#define IDX_PD3               3
#define IDX_PD20              4
#define IDX_PD21              5
#define IDX_PD22              6
#define GPIO_PIN_COUNT        7

/* LED 状态值（输出有效电平：低=亮）*/
#define XG_GPIO_LED_OFF       1    /* 高电平：灯灭 */
#define XG_GPIO_LED_ON        0    /* 低电平：灯亮 */
#define XG_GPIO_LED_BREATHE   2    /* 呼吸灯模式 */

/* ============================================
 * 光开关状态枚举
 * ============================================ */
typedef enum {
    XG_SWITCH_PORT_UNKNOWN = 0,  /* 未知（异常）*/
    XG_SWITCH_PORT_1      = 1,  /* 光路1 */
    XG_SWITCH_PORT_2      = 2,  /* 光路2 */
} xg_switch_port_t;

/* ============================================
 * 光开关检测结果
 * ============================================ */
typedef enum {
    XG_SWITCH_OK   = 0,   /* 正常 */
    XG_SWITCH_ERR  = 1,   /* 异常（PD0/PD1 同时高或同时低）*/
} xg_switch_detect_t;

/* ============================================
 * 光开关实时状态结构
 * ============================================ */
typedef struct {
    xg_switch_port_t  port;      /* 当前光路 */
    xg_switch_detect_t status;   /* 正常/异常 */
    int               pd0_val;    /* PD0 原始值（0/1）*/
    int               pd1_val;    /* PD1 原始值（0/1）*/
    int               pd21_val;   /* PD21 当前输出值 */
    int               pd22_val;   /* PD22 当前输出值 */
    int               pd20_val;   /* PD20 当前输出值（呼吸灯）*/
    uint64_t          last_switch_time; /* 上次切换时间（秒）*/
    uint32_t          switch_count;      /* 切换次数 */
} xg_switch_state_t;

/* ============================================
 * GPIO 驱动接口
 * ============================================ */

/**
 * @brief 初始化GPIO驱动
 * @return 0=成功，负值=失败
 */
int xg_gpio_init(void);

/**
 * @brief 反初始化GPIO驱动（释放资源）
 */
void xg_gpio_deinit(void);

/**
 * @brief 读取输入引脚状态（PD0/PD1）
 * @param pin_index IDX_PD0 或 IDX_PD1
 * @return 0 或 1，负值=错误
 */
int xg_gpio_input_get(int pin_index);

/**
 * @brief 设置输出引脚状态（PD2/PD3/PD20/PD21/PD22）
 * @param pin_index 引脚索引
 * @param value 0 或 1
 * @return 0=成功，负值=错误
 */
int xg_gpio_output_set(int pin_index, int value);

/**
 * @brief 获取光开关当前状态（读取PD0/PD1，判断光路）
 * @param state 输出参数，填入当前状态
 * @return 0=成功，负值=错误
 */
int xg_gpio_switch_read(xg_switch_state_t *state);

/**
 * @brief 执行光路切换（设置PD2/PD3控制继电器）
 * @param port 目标端口（1或2）
 * @return 0=成功，负值=错误
 */
int xg_gpio_switch_set(int port);

/**
 * @brief 设置系统运行灯状态（PD20）
 * @param status XG_GPIO_LED_ON / XG_GPIO_LED_OFF / XG_GPIO_LED_BREATHE
 * @return 0=成功，负值=错误
 */
int xg_gpio_power_led_set(int status);

/**
 * @brief 获取系统运行灯当前状态
 * @return XG_GPIO_LED_ON / XG_GPIO_LED_OFF / XG_GPIO_LED_BREATHE
 */
int xg_gpio_power_led_get(void);

#endif /* _XG1X2_GPIO_H_ */


/* ---- log/inc/xg1x2_log.h ---- */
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


/* ---- snmp/inc/xg1x2_snmp.h ---- */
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


/* ---- upgrade/inc/xg1x2_upgrade.h ---- */
/**
 * @file xg1x2_upgrade.h
 * @brief XG1X2 升级模块接口定义
 *
 * 分工说明：
 *   - 下载（do_download）      → 我们实现（SCP/TFTP 下载）
 *   - 验证（do_verify）        → 同事实现，我们提供调用接口
 *   - 执行（do_apply）         → 同事实现，我们提供调用接口
 *   - 重启（reboot）           → 我们实现（system reboot）
 *
 * CLI 命令示例：
 *   XG1X2# copy scp://user@192.168.5.50/ow-fw.bin fladisplay-fw.bin
 *   XG1X2# verify /sha256 fladisplay-fw.bin
 *   XG1X2# firmware apply fladisplay-fw.bin
 *   (升级成功后提示：Upgrade completed. Reboot now? [Y/N])
 *   XG1X2# reboot
 *
 * 升级包存放目录: /mnt/UDISK/upgrade/pkg/
 * 临时解压目录:   /mnt/UDISK/upgrade/tmp/
 */

#ifndef _XG1X2_UPGRADE_H_
#define _XG1X2_UPGRADE_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================
 * 错误码定义
 * ============================================ */
#define XG_UPG_OK              0
#define XG_UPG_ERR            -1
#define XG_UPG_ERR_PARAM      -2
#define XG_UPG_ERR_DOWNLOAD   -3
#define XG_UPG_ERR_VERIFY     -4
#define XG_UPG_ERR_APPLY      -5
#define XG_UPG_ERR_ROLLBACK   -6
#define XG_UPG_ERR_BUSY       -7
#define XG_UPG_ERR_NO_PACKAGE -8
#define XG_UPG_ERR_AUTH       -9
#define XG_UPG_ERR_CANCELLED -10

/* ============================================
 * 升级包信息
 * ============================================ */
typedef struct {
    char        version[32];        /* 固件版本，如 "1.2.0" */
    char        build_date[32];     /* 构建日期，如 "2026-03-22" */
    char        size[32];          /* 包大小，如 "15.2 MB" */
    char        checksum[64];     /* 校验和（MD5 或 SHA256） */
    char        description[128];   /* 更新说明 */
    char        reserved[128];
} xg_upgrade_pkg_info_t;

/* ============================================
 * 升级状态
 * ============================================ */
typedef struct {
    int         state;             /* 当前状态，见 XG_UPG_STATE_* */
    int         progress;           /* 进度 0~100 */
    int         error_code;         /* 最近一次错误码 */
    char        current_partition[32];  /* 当前运行的分区名 */
    char        standby_partition[32]; /* 备用分区名 */
    char        last_error[128];    /* 错误描述 */
    uint64_t    last_upgrade_time;  /* 上次升级时间戳 */
    xg_upgrade_pkg_info_t pkg_info; /* 已下载包的信息 */
    char        reserved[256];
} xg_upgrade_status_t;

/* 升级状态值 */
#define XG_UPG_STATE_IDLE          0   /* 空闲，可执行升级 */
#define XG_UPG_STATE_DOWNLOADING    1   /* 正在下载 */
#define XG_UPG_STATE_VERIFYING      2   /* 正在验证 */
#define XG_UPG_STATE_APPLYING       3   /* 正在执行升级 */
#define XG_UPG_STATE_REBOOTING      4   /* 准备重启 */
#define XG_UPG_STATE_FAILED         5   /* 失败 */

/* ============================================
 * 下载协议类型
 * ============================================ */
typedef enum {
    XG_UPG_PROTO_TFTP  = 0,
    XG_UPG_PROTO_FTP   = 1,
    XG_UPG_PROTO_SCP   = 2,
    XG_UPG_PROTO_HTTP  = 3,
    XG_UPG_PROTO_HTTPS = 4,
} xg_upg_proto_t;

/* ============================================
 * 校验类型
 * ============================================ */
typedef enum {
    XG_UPG_HASH_NONE   = 0,
    XG_UPG_HASH_MD5    = 1,
    XG_UPG_HASH_SHA256 = 2,
} xg_upg_hash_type_t;

/* ============================================
 * 进度回调
 * @param percent  进度 0~100
 * ============================================ */
typedef void (*xg_upg_progress_cb)(int percent);

/* ============================================
 * 同事提供的回调（验证和执行由同事实现）
 * ============================================ */

/**
 * @brief 同事实现的验证回调
 * @param pkg_path   升级包路径（完整路径）
 * @param hash_type  校验类型（MD5 或 SHA256）
 * @param expected   期望的校验值（字符串）
 * @return XG_UPG_OK 成功，其他失败
 *
 * @note 由同事填写实现：
 *   - 调用 sha256sum / md5sum 校验文件
 *   - 读取包内元数据（version.txt / pkg.info）
 *   - 填充 xg_upgrade_pkg_info_t（通过 xg1x2_upgrade_set_pkg_info）
 */
typedef int (*xg_upg_verify_fn)(const char *pkg_path,
                                 xg_upg_hash_type_t hash_type,
                                 const char *expected);

/**
 * @brief 同事实现的升级执行回调
 * @param pkg_path   升级包路径（完整路径）
 * @return XG_UPG_OK 成功，其他失败
 *
 * @note 由同事填写实现：
 *   - 解压升级包到临时目录
 *   - 检查包内容
 *   - 格式化备用 rootfs 分区
 *   - 写入备用分区
 *   - 更新 UBoot 环境变量指向备用分区
 */
typedef int (*xg_upg_apply_fn)(const char *pkg_path);

/* ============================================
 * 注册同事实现的回调
 * ============================================ */

/**
 * @brief 注册验证回调（由同事调用，或在初始化时注册）
 */
void xg1x2_upgrade_set_verify_callback(xg_upg_verify_fn fn);

/**
 * @brief 注册执行升级回调（由同事调用，或在初始化时注册）
 */
void xg1x2_upgrade_set_apply_callback(xg_upg_apply_fn fn);

/**
 * @brief 同事在验证成功后调用，填充包信息
 */
void xg1x2_upgrade_set_pkg_info(const xg_upgrade_pkg_info_t *info);

/* ============================================
 * 下载接口（我们实现）
 * @param url       下载地址
 *                  tftp://<host>/<file>
 *                  scp://[user[:pass]@]<host>:/<path>/<file>
 * @param local_name 保存到本地的文件名（不含路径）
 * @param cb        进度回调（传 NULL 表示无回调）
 * @return XG_UPG_OK 成功，XG_UPG_ERR_DOWNLOAD 失败
 * ============================================ */
int xg1x2_upgrade_download(const char *url, const char *local_name,
                           xg_upg_progress_cb cb);

/**
 * @brief 异步下载（在独立线程中执行，立即返回）
 * @param url        下载地址
 * @param local_name 保存文件名（NULL 使用 URL 中的文件名）
 * @note 此函数立即返回，实际下载在后台线程中进行
 */
void xg1x2_upgrade_download_async(const char *url, const char *local_name);

/* ============================================
 * 验证接口（调用同事的回调）
 * @param pkg_path   升级包路径（NULL 使用默认路径）
 * @param hash_type  校验类型（MD5 / SHA256）
 * @param expected   期望的校验值（字符串，NULL 表示跳过校验）
 * @return XG_UPG_OK 成功，XG_UPG_ERR_VERIFY 失败
 * ============================================ */
int xg1x2_upgrade_verify(const char *pkg_path,
                         xg_upg_hash_type_t hash_type,
                         const char *expected);

/* ============================================
 * 执行升级接口（调用同事的回调）
 * @note 执行后 CLI 会提示 "Upgrade completed. Reboot now? [Y/N]"
 * @param pkg_path  升级包路径（NULL 使用默认路径）
 * @return XG_UPG_OK 成功，XG_UPG_ERR_APPLY 失败
 * ============================================ */
int xg1x2_upgrade_apply(const char *pkg_path);

/* ============================================
 * 查询状态接口
 * ============================================ */
int xg1x2_upgrade_status(xg_upgrade_status_t *status);

/* ============================================
 * 获取已下载包的信息
 * ============================================ */
int xg1x2_upgrade_get_pkg_info(xg_upgrade_pkg_info_t *info);

/* ============================================
 * 取消当前操作（仅 downloading 时有效）
 * ============================================ */
int xg1x2_upgrade_cancel(void);

/* ============================================
 * 获取错误描述
 * ============================================ */
const char* xg1x2_upgrade_strerror(int err_code);

/* ============================================
 * 模块初始化（core 启动时调用一次）
 * ============================================ */
int xg1x2_upgrade_init(void);

/* ============================================
 * 模块退出
 * ============================================ */
void xg1x2_upgrade_exit(void);

/* ============================================
 * 重启接口（我们实现，在 firmware apply 成功后调用）
 * ============================================ */
int xg1x2_upgrade_reboot(void);

#ifdef __cplusplus
}
#endif

#endif /* _XG1X2_UPGRADE_H_ */


/* ==================== SOURCE FILES ==================== */

/* ---- lib/xg1x2_uds.c ---- */

/**
 * @file xg1x2_uds.c
 * @brief Unix Domain Socket 通信封装库
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <arpa/inet.h>

#include "xg1x2_common.h"

/* ============================================
 * 错误码实现
 * ============================================ */
const char* xg_strerror(int err)
{
    static const char *err_strings[] = {
        "Success",                       /* 0 */
        "Unknown error",                 /* -1 */
        "Invalid parameter",             /* -2 */
        "Out of memory",                 /* -3 */
        "Operation timeout",             /* -4 */
        "I/O error",                     /* -5 */
        "Operation not supported",      /* -6 */
        "Permission denied",            /* -7 */
        "Not found",                     /* -8 */
        "Device or resource busy",      /* -9 */
        "Already exists",                /* -10 */
        "Not initialized",              /* -11 */
    };
    
    int idx = -err;
    if (idx < 0 || idx >= (int)(sizeof(err_strings) / sizeof(err_strings[0]))) {
        return err_strings[1];
    }
    return err_strings[idx];
}

/* ============================================
 * UDS 客户端实现
 * ============================================ */

typedef struct {
    int                 sockfd;
    char                socket_path[256];
    struct sockaddr_un  addr;
    uint32_t            seq;
} xg_uds_client_t;

/**
 * @brief 创建UDS客户端
 */
xg_uds_client_t* xg_uds_client_create(const char *sock_path)
{
    if (!sock_path) {
        return NULL;
    }
    
    xg_uds_client_t *client = (xg_uds_client_t*)malloc(sizeof(xg_uds_client_t));
    if (!client) {
        return NULL;
    }
    
    memset(client, 0, sizeof(xg_uds_client_t));
    strncpy(client->socket_path, sock_path, sizeof(client->socket_path) - 1);
    
    return client;
}

/**
 * @brief 连接到UDS服务器
 */
int xg_uds_client_connect(xg_uds_client_t *client)
{
    if (!client) {
        return XG_ERR_INVALID_PARAM;
    }
    
    /* 创建socket */
    client->sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (client->sockfd < 0) {
        return XG_ERR;
    }
    
    /* 设置地址 */
    memset(&client->addr, 0, sizeof(client->addr));
    client->addr.sun_family = AF_UNIX;
    strncpy(client->addr.sun_path, client->socket_path, sizeof(client->addr.sun_path) - 1);
    
    /* 连接 */
    if (connect(client->sockfd, (struct sockaddr*)&client->addr, sizeof(client->addr)) < 0) {
        close(client->sockfd);
        client->sockfd = -1;
        return XG_ERR;
    }
    
    return XG_OK;
}

/**
 * @brief 断开连接
 */
void xg_uds_client_disconnect(xg_uds_client_t *client)
{
    if (client && client->sockfd >= 0) {
        close(client->sockfd);
        client->sockfd = -1;
    }
}

/**
 * @brief 销毁UDS客户端
 */
void xg_uds_client_destroy(xg_uds_client_t *client)
{
    if (client) {
        xg_uds_client_disconnect(client);
        free(client);
    }
}

/**
 * @brief 发送消息
 */
int xg_uds_client_send(xg_uds_client_t *client, uint8_t type, uint16_t cmd, 
                       const void *data, uint32_t data_len)
{
    if (!client || client->sockfd < 0) {
        return XG_ERR_NOT_INITIALIZED;
    }
    
    /* 构建消息头 */
    xg_uds_header_t header;
    header.magic = htonl(XG_UDS_MAGIC);
    header.version = htons(XG_UDS_VERSION);
    header.type = type;
    header.cmd = htons(cmd);
    header.length = htonl(data_len);
    header.seq = htonl(++client->seq);
    header.reserved = 0;
    
    /* 发送头 */
    ssize_t total = sizeof(header);
    ssize_t sent = 0;
    const uint8_t *buf = (const uint8_t*)&header;
    
    while (sent < total) {
        ssize_t n = send(client->sockfd, buf + sent, total - sent, 0);
        if (n < 0) {
            if (errno == EINTR) continue;
            return XG_ERR_IO;
        }
        sent += n;
    }
    
    /* 发送数据 */
    if (data && data_len > 0) {
        buf = (const uint8_t*)data;
        total = data_len;
        sent = 0;
        
        while (sent < total) {
            ssize_t n = send(client->sockfd, buf + sent, total - sent, 0);
            if (n < 0) {
                if (errno == EINTR) continue;
                return XG_ERR_IO;
            }
            sent += n;
        }
    }
    
    return XG_OK;
}

/**
 * @brief 接收消息
 */
int xg_uds_client_recv(xg_uds_client_t *client, uint8_t *type, uint16_t *cmd,
                       void *data, uint32_t *data_len, int timeout_ms)
{
    if (!client || client->sockfd < 0) {
        return XG_ERR_NOT_INITIALIZED;
    }
    
    /* 使用select实现超时 */
    if (timeout_ms > 0) {
        fd_set rfds;
        struct timeval tv;
        
        FD_ZERO(&rfds);
        FD_SET(client->sockfd, &rfds);
        
        tv.tv_sec = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;
        
        int ret = select(client->sockfd + 1, &rfds, NULL, NULL, &tv);
        if (ret <= 0) {
            return XG_ERR_TIMEOUT;
        }
    }
    
    /* 接收头 */
    xg_uds_header_t header;
    ssize_t total = sizeof(header);
    ssize_t received = 0;
    uint8_t *buf = (uint8_t*)&header;
    
    while (received < total) {
        ssize_t n = recv(client->sockfd, buf + received, total - received, 0);
        if (n <= 0) {
            if (n == 0) {
                return XG_ERR;  /* 连接关闭 */
            }
            if (errno == EINTR) continue;
            return XG_ERR_IO;
        }
        received += n;
    }
    
    /* 解析头 */
    uint32_t magic = ntohl(header.magic);
    if (magic != XG_UDS_MAGIC) {
        return XG_ERR;
    }
    
    if (type) *type = header.type;
    if (cmd) *cmd = ntohs(header.cmd);
    
    uint32_t len = ntohl(header.length);
    if (data_len) *data_len = len;
    
    /* 接收数据 */
    if (data && len > 0) {
        /* 检查缓冲区大小 */
        if (data_len == NULL || len > *data_len) {
            return XG_ERR_NO_MEMORY;
        }
        
        total = len;
        received = 0;
        buf = (uint8_t*)data;
        
        while (received < total) {
            ssize_t n = recv(client->sockfd, buf + received, total - received, 0);
            if (n <= 0) {
                if (n == 0) {
                    return XG_ERR;
                }
                if (errno == EINTR) continue;
                return XG_ERR_IO;
            }
            received += n;
        }
    }
    
    return XG_OK;
}

/**
 * @brief 发送命令并等待响应
 */
int xg_uds_client_call(xg_uds_client_t *client, uint16_t cmd, 
                       const void *send_data, uint32_t send_len,
                       void *recv_data, uint32_t *recv_len, int timeout_ms)
{
    int ret;
    
    /* 发送请求 */
    ret = xg_uds_client_send(client, XG_MSG_TYPE_CMD, cmd, send_data, send_len);
    if (ret != XG_OK) {
        return ret;
    }
    
    /* 接收响应 */
    uint8_t rsp_type;
    uint16_t rsp_cmd;
    ret = xg_uds_client_recv(client, &rsp_type, &rsp_cmd, recv_data, recv_len, timeout_ms);
    if (ret != XG_OK) {
        return ret;
    }
    
    if (rsp_type != XG_MSG_TYPE_RSP) {
        return XG_ERR;
    }
    
    return XG_OK;
}

/* ============================================
 * UDS 服务器端实现
 * ============================================ */

typedef struct {
    int                 sockfd;
    char                socket_path[256];
    struct sockaddr_un  addr;
} xg_uds_server_t;

/**
 * @brief 创建UDS服务器
 */
xg_uds_server_t* xg_uds_server_create(const char *sock_path)
{
    if (!sock_path) {
        return NULL;
    }
    
    xg_uds_server_t *server = (xg_uds_server_t*)malloc(sizeof(xg_uds_server_t));
    if (!server) {
        return NULL;
    }
    
    memset(server, 0, sizeof(xg_uds_server_t));
    strncpy(server->socket_path, sock_path, sizeof(server->socket_path) - 1);
    
    return server;
}

/**
 * @brief 启动UDS服务器
 */
int xg_uds_server_start(xg_uds_server_t *server, int backlog)
{
    if (!server) {
        return XG_ERR_INVALID_PARAM;
    }
    
    /* 创建socket */
    server->sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server->sockfd < 0) {
        return XG_ERR;
    }
    
    /* 设置地址 */
    memset(&server->addr, 0, sizeof(server->addr));
    server->addr.sun_family = AF_UNIX;
    strncpy(server->addr.sun_path, server->socket_path, sizeof(server->addr.sun_path) - 1);
    
    /* 删除已存在的socket文件 */
    unlink(server->socket_path);
    
    /* 绑定 */
    if (bind(server->sockfd, (struct sockaddr*)&server->addr, sizeof(server->addr)) < 0) {
        close(server->sockfd);
        server->sockfd = -1;
        return XG_ERR;
    }
    
    /* 设置权限 */
    chmod(server->socket_path, 0777);
    
    /* 监听 */
    if (listen(server->sockfd, backlog > 0 ? backlog : 5) < 0) {
        close(server->sockfd);
        server->sockfd = -1;
        return XG_ERR;
    }
    
    return XG_OK;
}

/**
 * @brief 停止UDS服务器
 */
void xg_uds_server_stop(xg_uds_server_t *server)
{
    if (server) {
        if (server->sockfd >= 0) {
            close(server->sockfd);
            server->sockfd = -1;
        }
        unlink(server->socket_path);
    }
}

/**
 * @brief 销毁UDS服务器
 */
void xg_uds_server_destroy(xg_uds_server_t *server)
{
    if (server) {
        xg_uds_server_stop(server);
        free(server);
    }
}

/**
 * @brief 接受客户端连接
 */
int xg_uds_server_accept(xg_uds_server_t *server)
{
    if (!server || server->sockfd < 0) {
        return -1;
    }
    
    struct sockaddr_un client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    int client_fd = accept(server->sockfd, (struct sockaddr*)&client_addr, &client_len);
    return client_fd;
}

/* 接收客户端消息(类似客户端recv) */
int xg_uds_recv(int fd, uint8_t *type, uint16_t *cmd, void *data, uint32_t *data_len, int timeout_ms)
{
    if (timeout_ms > 0) {
        fd_set rfds;
        struct timeval tv;
        
        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);
        
        tv.tv_sec = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;
        
        int ret = select(fd + 1, &rfds, NULL, NULL, &tv);
        if (ret <= 0) {
            return XG_ERR_TIMEOUT;
        }
    }
    
    xg_uds_header_t header;
    ssize_t total = sizeof(header);
    ssize_t received = 0;
    uint8_t *buf = (uint8_t*)&header;
    
    while (received < total) {
        ssize_t n = recv(fd, buf + received, total - received, 0);
        if (n <= 0) {
            if (n == 0) return XG_ERR;
            if (errno == EINTR) continue;
            return XG_ERR_IO;
        }
        received += n;
    }
    
    uint32_t magic = ntohl(header.magic);
    if (magic != XG_UDS_MAGIC) {
        return XG_ERR;
    }
    
    if (type) *type = header.type;
    if (cmd) *cmd = ntohs(header.cmd);
    
    uint32_t len = ntohl(header.length);
    if (data_len) *data_len = len;
    
    if (data && len > 0) {
        if (data_len == NULL || len > *data_len) {
            return XG_ERR_NO_MEMORY;
        }
        
        total = len;
        received = 0;
        buf = (uint8_t*)data;
        
        while (received < total) {
            ssize_t n = recv(fd, buf + received, total - received, 0);
            if (n <= 0) {
                if (n == 0) return XG_ERR;
                if (errno == EINTR) continue;
                return XG_ERR_IO;
            }
            received += n;
        }
    }
    
    return XG_OK;
}

/* 发送响应给客户端 */
int xg_uds_send(int fd, uint8_t type, uint16_t cmd, const void *data, uint32_t data_len)
{
    xg_uds_header_t header;
    header.magic = htonl(XG_UDS_MAGIC);
    header.version = htons(XG_UDS_VERSION);
    header.type = type;
    header.cmd = htons(cmd);
    header.length = htonl(data_len);
    header.seq = 0;
    header.reserved = 0;
    
    ssize_t total = sizeof(header);
    ssize_t sent = 0;
    const uint8_t *buf = (const uint8_t*)&header;
    
    while (sent < total) {
        ssize_t n = send(fd, buf + sent, total - sent, 0);
        if (n < 0) {
            if (errno == EINTR) continue;
            return XG_ERR_IO;
        }
        sent += n;
    }
    
    if (data && data_len > 0) {
        buf = (const uint8_t*)data;
        total = data_len;
        sent = 0;
        
        while (sent < total) {
            ssize_t n = send(fd, buf + sent, total - sent, 0);
            if (n < 0) {
                if (errno == EINTR) continue;
                return XG_ERR_IO;
            }
            sent += n;
        }
    }
    
    return XG_OK;
}


/* ---- driver/src/xg1x2_gpio.c ---- */

/**
 * @file xg1x2_gpio.c
 * @brief GPIO驱动实现
 *
 * ARM:  sysfs 方式操作 /sys/class/gpio（稳定可靠，无 libgpiod 依赖）
 * x86:  模拟模式（内存状态，无真实硬件）
 *
 * 架构区分通过编译选项 XG_ARCH_ARM / XG_ARCH_X86
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>

#include "xg1x2_gpio.h"
#include "../../core/inc/xg1x2_common.h"

/* ============================================
 * 引脚表（7个引脚）
 * ============================================ */
typedef struct {
    int gpio;          /* GPIO 编号 */
    int dir_output;    /* 1=输出，0=输入 */
} gpio_pin_t;

static const gpio_pin_t g_pins[GPIO_PIN_COUNT] = {
    [IDX_PD0]  = { GPIO_PD0,  0 },   /* 输入 */
    [IDX_PD1]  = { GPIO_PD1,  0 },   /* 输入 */
    [IDX_PD2]  = { GPIO_PD2,  1 },   /* 输出：切换到1 */
    [IDX_PD3]  = { GPIO_PD3,  1 },   /* 输出：切换到2 */
    [IDX_PD20] = { GPIO_PD20, 1 },   /* 输出：系统运行灯 */
    [IDX_PD21] = { GPIO_PD21, 1 },   /* 输出：1路灯 */
    [IDX_PD22] = { GPIO_PD22, 1 },   /* 输出：2路灯 */
};

#define SYSFS_GPIO_DIR     "/sys/class/gpio"
#define SYSFS_EXPORT      SYSFS_GPIO_DIR "/export"
#define SYSFS_UNEXPORT    SYSFS_GPIO_DIR "/unexport"
#define PATH_GPIO_VALUE   SYSFS_GPIO_DIR "/gpio%d/value"
#define PATH_GPIO_DIR     SYSFS_GPIO_DIR "/gpio%d/direction"

/* ============================================
 * ARM 实现：sysfs 方式
 * ============================================ */
#if XG_ARCH_ARM

static int g_gpio_initialized = 0;

/* 写 sysfs 文件 */
static int sysfs_write(const char *path, const char *val)
{
    int fd = open(path, O_WRONLY);
    if (fd < 0) {
        return -1;
    }
    if (write(fd, val, strlen(val)) < 0) {
        close(fd);
        return -1;
    }
    close(fd);
    return 0;
}

/* 读 sysfs 文件（读取引脚值）*/
static int sysfs_read_int(const char *path)
{
    char buf[8] = {0};
    int fd = open(path, O_RDONLY);
    if (fd < 0) return -1;
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0) return -1;
    return (buf[0] == '0') ? 0 : 1;
}

/* 导出引脚 */
static int gpio_export(int gpio_num)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", gpio_num);
    if (sysfs_write(SYSFS_EXPORT, buf) != 0) {
        /* 已导出不算错 */
        return 0;
    }
    usleep(200000); /* 等待 udev 创建节点 */
    return 0;
}

/* 取消导出 */
static int gpio_unexport(int gpio_num)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", gpio_num);
    return sysfs_write(SYSFS_UNEXPORT, buf);
}

/* 设置引脚方向 */
static int gpio_set_dir(int gpio_num, int output)
{
    char path[64];
    snprintf(path, sizeof(path), PATH_GPIO_DIR, gpio_num);
    return sysfs_write(path, output ? "out" : "in");
}

/* 读取引脚值 */
static int gpio_get_value(int gpio_num)
{
    char path[64];
    snprintf(path, sizeof(path), PATH_GPIO_VALUE, gpio_num);
    return sysfs_read_int(path);
}

/* 设置引脚值 */
static int gpio_set_value(int gpio_num, int value)
{
    char path[64];
    snprintf(path, sizeof(path), PATH_GPIO_VALUE, gpio_num);
    return sysfs_write(path, value ? "1" : "0");
}

/* 初始化GPIO：导出所有引脚并设置方向 */
int xg_gpio_init(void)
{
    if (g_gpio_initialized) {
        return XG_OK;
    }

    printf("[GPIO] Initializing (sysfs, HARDWARE mode)...\n");

    /* 导出所有引脚 */
    for (int i = 0; i < GPIO_PIN_COUNT; i++) {
        int gpio = g_pins[i].gpio;
        if (gpio_export(gpio) != 0) {
            fprintf(stderr, "[GPIO] Failed to export GPIO %d\n", gpio);
            return XG_ERR_IO;
        }
        usleep(50000); /* 50ms 稳定 */
    }

    /* 设置方向 */
    for (int i = 0; i < GPIO_PIN_COUNT; i++) {
        if (gpio_set_dir(g_pins[i].gpio, g_pins[i].dir_output) != 0) {
            fprintf(stderr, "[GPIO] Failed to set direction for GPIO %d\n",
                    g_pins[i].gpio);
            return XG_ERR_IO;
        }
    }

    /* 初始状态：PD2=0(低), PD3=1(高) = 默认光路1 */
    gpio_set_value(GPIO_PD2, 0);
    gpio_set_value(GPIO_PD3, 1);
    /* 初始LED：两路指示灯灭 */
    gpio_set_value(GPIO_PD21, 1); /* 高=灭 */
    gpio_set_value(GPIO_PD22, 1); /* 高=灭 */
    /* PD20 由呼吸灯线程控制，初始设为低（亮）*/
    gpio_set_value(GPIO_PD20, 0);

    g_gpio_initialized = 1;
    printf("[GPIO] Initialized successfully (HARDWARE mode)\n");
    return XG_OK;
}

/* 反初始化：取消导出 */
void xg_gpio_deinit(void)
{
    if (!g_gpio_initialized) return;

    /* 所有输出设为低再取消导出 */
    for (int i = 0; i < GPIO_PIN_COUNT; i++) {
        if (g_pins[i].dir_output) {
            gpio_set_value(g_pins[i].gpio, 0);
        }
        gpio_unexport(g_pins[i].gpio);
    }
    g_gpio_initialized = 0;
    printf("[GPIO] Deinitialized\n");
}

/* 读取输入引脚 */
int xg_gpio_input_get(int pin_index)
{
    if (pin_index < 0 || pin_index >= GPIO_PIN_COUNT) return XG_ERR_INVALID_PARAM;
    if (g_pins[pin_index].dir_output != 0) return XG_ERR_INVALID_PARAM;
    return gpio_get_value(g_pins[pin_index].gpio);
}

/* 设置输出引脚 */
int xg_gpio_output_set(int pin_index, int value)
{
    if (pin_index < 0 || pin_index >= GPIO_PIN_COUNT) return XG_ERR_INVALID_PARAM;
    if (g_pins[pin_index].dir_output == 0) return XG_ERR_INVALID_PARAM;
    return gpio_set_value(g_pins[pin_index].gpio, value ? 1 : 0);
}

/* 读取光开关状态（读PD0和PD1）*/
int xg_gpio_switch_read(xg_switch_state_t *state)
{
    if (!state) return XG_ERR_INVALID_PARAM;

    int pd0 = xg_gpio_input_get(IDX_PD0);  /* 0=低，1=高 */
    int pd1 = xg_gpio_input_get(IDX_PD1);  /* 0=低，1=高 */

    state->pd0_val = pd0;
    state->pd1_val = pd1;

    /* 判断光路：
     * PD0低(0) + PD1高(1) = 光路1
     * PD0高(1) + PD1低(0) = 光路2
     * 同时高或同时低 = 异常
     */
    if (pd0 == 0 && pd1 == 1) {
        state->port   = XG_SWITCH_PORT_1;
        state->status = XG_SWITCH_OK;
    } else if (pd0 == 1 && pd1 == 0) {
        state->port   = XG_SWITCH_PORT_2;
        state->status = XG_SWITCH_OK;
    } else {
        state->port   = XG_SWITCH_PORT_UNKNOWN;
        state->status = XG_SWITCH_ERR; /* 同时高或同时低 = 异常 */
    }

    /* LED 输出跟随输入状态（低亮）*/
    int pd21 = (pd0 == 0) ? 0 : 1;  /* PD0低→PD21低(亮)，PD0高→PD21高(灭) */
    int pd22 = (pd1 == 0) ? 0 : 1;  /* PD1低→PD22低(亮)，PD1高→PD22高(灭) */

    state->pd21_val = pd21;
    state->pd22_val = pd22;

    /* 更新 LED 输出 */
    gpio_set_value(GPIO_PD21, pd21);
    gpio_set_value(GPIO_PD22, pd22);

    return XG_OK;
}

/* 执行光路切换 */
int xg_gpio_switch_set(int port)
{
    if (port != 1 && port != 2) return XG_ERR_INVALID_PARAM;

    if (port == 1) {
        /* 切换到光路1：PD2低电平，PD3高电平 */
        gpio_set_value(GPIO_PD2, 0);
        gpio_set_value(GPIO_PD3, 1);
        printf("[GPIO] Switch SET to port 1 (PD2=0, PD3=1)\n");
    } else {
        /* 切换到光路2：PD2高电平，PD3低电平 */
        gpio_set_value(GPIO_PD2, 1);
        gpio_set_value(GPIO_PD3, 0);
        printf("[GPIO] Switch SET to port 2 (PD2=1, PD3=0)\n");
    }

    /* 切换后短暂延迟让继电器稳定 */
    usleep(100000); /* 100ms */

    return XG_OK;
}

/* 系统运行灯 */
int xg_gpio_power_led_set(int status)
{
    return gpio_set_value(GPIO_PD20, status == XG_GPIO_LED_ON ? 0 : 1);
}

int xg_gpio_power_led_get(void)
{
    int v = gpio_get_value(GPIO_PD20);
    return (v == 0) ? XG_GPIO_LED_ON : XG_GPIO_LED_OFF;
}

/**
 * @brief 获取当前光路（仅返回端口号，兼容旧接口）
 * @return 1=光路1, 2=光路2, 负值=错误
 */
int xg_gpio_switch_get(void)
{
    xg_switch_state_t st;
    if (xg_gpio_switch_read(&st) != XG_OK) {
        return XG_ERR_IO;
    }
    if (st.port == XG_SWITCH_PORT_1) return 1;
    if (st.port == XG_SWITCH_PORT_2) return 2;
    return (int)st.port;
}

#endif /* XG_ARCH_ARM */


/* ============================================
 * x86 模拟模式
 * ============================================ */
#if XG_ARCH_X86

#include <sys/time.h>

typedef struct {
    int port;          /* 当前光路：1/2 */
    int status;        /* 0=正常，1=异常 */
    int pd0;           /* PD0 原始值 */
    int pd1;           /* PD1 原始值 */
    int pd2;           /* PD2 输出值 */
    int pd3;           /* PD3 输出值 */
    int pd20;          /* PD20 LED */
    int pd21;          /* PD21 LED */
    int pd22;          /* PD22 LED */
    int switch_count;  /* 切换次数 */
    uint64_t last_switch_time;
    pthread_mutex_t mutex;
} gpio_sim_t;

static gpio_sim_t g_sim = {
    .port  = 1,
    .pd0   = 0,   /* 默认：PD0低=光路1 */
    .pd1   = 1,   /* 默认：PD1高 */
    .pd2   = 0,   /* PD2低=切到1 */
    .pd3   = 1,   /* PD3高 */
    .pd20  = 0,   /* 系统灯亮 */
    .pd21  = 1,   /* PD21高=灭 */
    .pd22  = 1,   /* PD22高=灭（光路1时）*/
    .switch_count = 0,
};

static int g_initialized = 0;

int xg_gpio_init(void)
{
    if (g_initialized) return XG_OK;
    pthread_mutex_init(&g_sim.mutex, NULL);
    g_initialized = 1;
    printf("[GPIO-SIM] Initialized (SIMULATION mode, port=%d)\n", g_sim.port);
    return XG_OK;
}

void xg_gpio_deinit(void)
{
    if (!g_initialized) return;
    pthread_mutex_destroy(&g_sim.mutex);
    g_initialized = 0;
    printf("[GPIO-SIM] Deinitialized\n");
}

int xg_gpio_input_get(int pin_index)
{
    if (pin_index < 0 || pin_index >= GPIO_PIN_COUNT) return XG_ERR_INVALID_PARAM;
    pthread_mutex_lock(&g_sim.mutex);
    int val = 0;
    if (pin_index == IDX_PD0) val = g_sim.pd0;
    else if (pin_index == IDX_PD1) val = g_sim.pd1;
    else val = XG_ERR_INVALID_PARAM;
    pthread_mutex_unlock(&g_sim.mutex);
    return val;
}

int xg_gpio_output_set(int pin_index, int value)
{
    if (pin_index < 0 || pin_index >= GPIO_PIN_COUNT) return XG_ERR_INVALID_PARAM;
    if (g_pins[pin_index].dir_output == 0) return XG_ERR_INVALID_PARAM;
    pthread_mutex_lock(&g_sim.mutex);
    if (pin_index == IDX_PD2) g_sim.pd2 = value;
    else if (pin_index == IDX_PD3) g_sim.pd3 = value;
    else if (pin_index == IDX_PD20) g_sim.pd20 = value;
    else if (pin_index == IDX_PD21) g_sim.pd21 = value;
    else if (pin_index == IDX_PD22) g_sim.pd22 = value;
    pthread_mutex_unlock(&g_sim.mutex);
    return XG_OK;
}

int xg_gpio_switch_read(xg_switch_state_t *state)
{
    if (!state) return XG_ERR_INVALID_PARAM;
    pthread_mutex_lock(&g_sim.mutex);

    state->pd0_val = g_sim.pd0;
    state->pd1_val = g_sim.pd1;
    state->pd21_val = g_sim.pd21;
    state->pd22_val = g_sim.pd22;
    state->pd20_val = g_sim.pd20;
    state->switch_count = g_sim.switch_count;
    state->last_switch_time = g_sim.last_switch_time;

    if (g_sim.pd0 == 0 && g_sim.pd1 == 1) {
        state->port = XG_SWITCH_PORT_1;
        state->status = XG_SWITCH_OK;
    } else if (g_sim.pd0 == 1 && g_sim.pd1 == 0) {
        state->port = XG_SWITCH_PORT_2;
        state->status = XG_SWITCH_OK;
    } else {
        state->port = XG_SWITCH_PORT_UNKNOWN;
        state->status = XG_SWITCH_ERR;
    }

    pthread_mutex_unlock(&g_sim.mutex);
    return XG_OK;
}

int xg_gpio_switch_set(int port)
{
    if (port != 1 && port != 2) return XG_ERR_INVALID_PARAM;
    pthread_mutex_lock(&g_sim.mutex);

    struct timeval tv;
    gettimeofday(&tv, NULL);

    if (port == 1) {
        g_sim.pd2 = 0;
        g_sim.pd3 = 1;
        /* 模拟：PD0低(0) + PD1高(1) = 光路1 */
        g_sim.pd0 = 0;
        g_sim.pd1 = 1;
        g_sim.pd21 = 0; /* PD0低→LED亮 */
        g_sim.pd22 = 1; /* PD1高→LED灭 */
    } else {
        g_sim.pd2 = 1;
        g_sim.pd3 = 0;
        /* 模拟：PD0高(1) + PD1低(0) = 光路2 */
        g_sim.pd0 = 1;
        g_sim.pd1 = 0;
        g_sim.pd21 = 1; /* PD0高→LED灭 */
        g_sim.pd22 = 0; /* PD1低→LED亮 */
    }

    g_sim.port = port;
    g_sim.switch_count++;
    g_sim.last_switch_time = (uint64_t)tv.tv_sec;
    g_sim.status = XG_SWITCH_OK;

    pthread_mutex_unlock(&g_sim.mutex);

    printf("[GPIO-SIM] Switch SET to port %d\n", port);
    return XG_OK;
}

int xg_gpio_power_led_set(int status)
{
    pthread_mutex_lock(&g_sim.mutex);
    g_sim.pd20 = (status == XG_GPIO_LED_ON) ? 0 : 1;
    pthread_mutex_unlock(&g_sim.mutex);
    return XG_OK;
}

int xg_gpio_power_led_get(void)
{
    int v;
    pthread_mutex_lock(&g_sim.mutex);
    v = g_sim.pd20;
    pthread_mutex_unlock(&g_sim.mutex);
    return (v == 0) ? XG_GPIO_LED_ON : XG_GPIO_LED_OFF;
}

/**
 * @brief 获取当前光路（x86 模拟：返回内存中的端口）
 */
int xg_gpio_switch_get(void)
{
    pthread_mutex_lock(&g_sim.mutex);
    int port = g_sim.port;
    pthread_mutex_unlock(&g_sim.mutex);
    return port;
}

#endif /* XG_ARCH_X86 */


/* ---- log/src/xg1x2_log.c ---- */

/**
 * @file xg1x2_log.c
 * @brief 日志管理实现 - 基于rsyslog
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <time.h>
#include <sys/time.h>
#include <pthread.h>
#include <syslog.h>
#include <sys/stat.h>

#include "xg1x2_log.h"

/* 简单的错误码定义，避免与common.h冲突 */
#define LOG_OK          0
#define LOG_RET_ERR     -1
#define LOG_ERR_INVALID_PARAM -2

/* 日志文件路径 */
#define LOG_FILE_PATH    "/var/log/xg1x2/xg1x2.log"
#define LOG_DIR_PATH    "/var/log/xg1x2"

/* 全局配置 */
static struct {
    char syslog_addr[MAX_SYSLOG_TARGETS][64];
    int  syslog_port[MAX_SYSLOG_TARGETS];
    int  syslog_count;
    int  enabled;
    pthread_mutex_t mutex;
} g_log_config = {
    .enabled = 1,
    .syslog_count = 0,
};

/* 日志级别字符串 */
static const char *level_str[] = {
    "EMERG", "ALERT", "CRIT", "ERROR", "WARN", "NOTICE", "INFO", "DEBUG"
};

/* 日志源字符串 */
static const char *source_str[] = {
    "CORE", "SYSTEM", "SWITCH", "CONFIG", "ALARM", "CLI"
};

/**
 * @brief 获取毫秒级时间戳
 */
static void get_timestamp(char *buf, int len)
{
    struct timeval tv;
    struct tm *tm;
    
    gettimeofday(&tv, NULL);
    tm = localtime(&tv.tv_sec);
    
    /* 格式: YYYY-MM-DD HH:MM:SS.mmm */
    snprintf(buf, len, "%04d-%02d-%02d %02d:%02d:%02d.%03ld",
             tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday,
             tm->tm_hour, tm->tm_min, tm->tm_sec,
             tv.tv_usec / 1000);
}

/**
 * @brief 统计日志文件行数
 */
static int count_log_lines(void)
{
    FILE *fp = fopen(LOG_FILE_PATH, "r");
    if (!fp) return 0;
    
    int count = 0;
    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        count++;
    }
    fclose(fp);
    return count;
}

/**
 * @brief 删除日志文件第一行（截断最旧日志）
 */
static void truncate_oldest_log(void)
{
    FILE *fp = fopen(LOG_FILE_PATH, "r");
    if (!fp) return;
    
    char tmp_path[] = "/tmp/xg1x2_log.tmp";
    FILE *tmp_fp = fopen(tmp_path, "w");
    if (!tmp_fp) {
        fclose(fp);
        return;
    }
    
    char line[512];
    fgets(line, sizeof(line), fp);  // 跳过第一行
    while (fgets(line, sizeof(line), fp)) {
        fputs(line, tmp_fp);
    }
    
    fclose(fp);
    fclose(tmp_fp);
    
    remove(LOG_FILE_PATH);
    rename(tmp_path, LOG_FILE_PATH);
}

/**
 * @brief 写日志到文件
 */
static void write_log_file(const char *timestamp, int level, int source, const char *msg)
{
    /* 检查行数，超过1200行则删除最旧行 */
    int current_lines = count_log_lines();
    if (current_lines >= MAX_LOG_LINES) {
        truncate_oldest_log();
    }
    
    FILE *fp;
    
    /* 确保目录存在 */
    mkdir(LOG_DIR_PATH, 0755);
    
    fp = fopen(LOG_FILE_PATH, "a");
    if (!fp) {
        return;
    }
    
    fprintf(fp, "%s [%s] [%s] %s\n",
            timestamp,
            level_str[level % 8],
            source_str[(source % 6)],
            msg);
    
    fflush(fp);
    fclose(fp);
}

/**
 * @brief 发送日志到syslog服务器
 */
static void send_syslog(int level, int source, const char *msg)
{
    if (!g_log_config.enabled || g_log_config.syslog_count == 0) {
        return;
    }
    
    /* 通过系统syslog发送 */
    int syslog_level;
    switch (level) {
        case LOG_EMERG:   syslog_level = LOG_EMERG; break;
        case LOG_ALERT:   syslog_level = LOG_ALERT; break;
        case LOG_CRIT:    syslog_level = LOG_CRIT; break;
        case LOG_ERR:     syslog_level = LOG_ERR; break;
        case LOG_WARNING: syslog_level = LOG_WARNING; break;
        case LOG_NOTICE:  syslog_level = LOG_NOTICE; break;
        case LOG_INFO:    syslog_level = LOG_INFO; break;
        default:          syslog_level = LOG_DEBUG; break;
    }
    
    /* 设置facility为LOCAL0-7 */
    setlogmask(LOG_UPTO(LOG_DEBUG));
    openlog("XG1X2", LOG_PID, LOG_LOCAL0);
    
    syslog(syslog_level, "[%s] %s", source_str[(source % 6)], msg);
    
    closelog();
}

/**
 * @brief 初始化日志模块
 */
int xg_log_init(void)
{
    printf("[Log] Initializing log module...\n");
    
    pthread_mutex_init(&g_log_config.mutex, NULL);
    g_log_config.enabled = 1;
    g_log_config.syslog_count = 0;
    
    /* 确保日志目录存在 */
    mkdir(LOG_DIR_PATH, 0755);
    
    /* 写入启动日志 */
    xg_log(LOG_INFO, LOG_SRC_SYSTEM, "XG1X2 Optical Switch started");
    
    printf("[Log] Log module initialized\n");
    return LOG_OK;
}

/**
 * @brief 停止日志模块
 */
void xg_log_stop(void)
{
    xg_log(LOG_INFO, LOG_SRC_SYSTEM, "XG1X2 Optical Switch stopped");
    pthread_mutex_destroy(&g_log_config.mutex);
    printf("[Log] Log module stopped\n");
}

/**
 * @brief 写日志
 */
void xg_log(int level, int source, const char *fmt, ...)
{
    char timestamp[64];
    char message[1024];
    va_list args;
    
    if (!g_log_config.enabled) {
        return;
    }
    
    /* 获取时间戳 */
    get_timestamp(timestamp, sizeof(timestamp));
    
    /* 格式化消息 */
    va_start(args, fmt);
    vsnprintf(message, sizeof(message), fmt, args);
    va_end(args);
    
    /* 写入本地文件 */
    write_log_file(timestamp, level, source, message);
    
    /* 发送到远程syslog */
    send_syslog(level, source, message);
}

/**
 * @brief 配置syslog目标
 */
int xg_log_config_syslog(int idx, const char *addr, int port)
{
    if (idx < 0 || idx >= MAX_SYSLOG_TARGETS || !addr) {
        return LOG_ERR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_log_config.mutex);
    
    snprintf(g_log_config.syslog_addr[idx], sizeof(g_log_config.syslog_addr[idx]),
             "%s", addr);
    g_log_config.syslog_port[idx] = port;
    
    if (idx >= g_log_config.syslog_count) {
        g_log_config.syslog_count = idx + 1;
    }
    
    pthread_mutex_unlock(&g_log_config.mutex);
    
    xg_log(LOG_INFO, LOG_SRC_CONFIG, "Syslog target %d: %s:%d", idx + 1, addr, port);
    
    return LOG_OK;
}

/**
 * @brief 获取日志
 * @param buf 输出缓冲区
 * @param max_len 缓冲区最大长度
 * @param lines 要显示的行数（从最新开始）
 * @param page 页码（1-based，1=最新页，每页10行）
 */
int xg_log_get(char *buf, int max_len, int page)
{
    FILE *fp;
    char line[512];
    char lines[MAX_LOG_LINES][256];
    int total_lines = 0;
    int offset = 0;
    
    if (!buf || max_len <= 0 || page < 1) {
        return LOG_ERR_INVALID_PARAM;
    }
    
    buf[0] = '\0';
    
    /* 读取所有日志行到内存 */
    fp = fopen(LOG_FILE_PATH, "r");
    if (!fp) {
        strncpy(buf, "No log available.\r\n", max_len - 1);
        buf[max_len - 1] = '\0';
        return LOG_OK;
    }
    
    while (fgets(line, sizeof(line), fp) && total_lines < MAX_LOG_LINES) {
        /* 去除行首空白字符 */
        char *p = line;
        while (*p == ' ' || *p == '\t' || *p == '\r') p++;
        
        /* 去除行尾换行符 */
        int len = strlen(p);
        if (len > 0 && (p[len-1] == '\n' || p[len-1] == '\r')) {
            p[--len] = '\0';
        }
        
        strncpy(lines[total_lines], p, sizeof(lines[0]) - 1);
        lines[total_lines][sizeof(lines[0]) - 1] = '\0';
        total_lines++;
    }
    fclose(fp);
    
    /* 计算总页数 */
    int total_pages = (total_lines + LOG_PAGE_SIZE - 1) / LOG_PAGE_SIZE;
    if (total_pages == 0) total_pages = 1;
    
    /* 检查页码是否超出范围 */
    if (page > total_pages) {
        snprintf(buf, max_len, "Error: Page number exceeds maximum (%d).\r\n", total_pages);
        return LOG_OK;
    }
    
    /* 计算起始索引（page=1显示最新的） */
    int start_idx = total_lines - page * LOG_PAGE_SIZE;
    int end_idx = total_lines - (page - 1) * LOG_PAGE_SIZE;
    if (start_idx < 0) start_idx = 0;
    if (end_idx > total_lines) end_idx = total_lines;
    
    /* 检查该页是否有内容 */
    if (start_idx >= end_idx) {
        snprintf(buf, max_len, "No log content for page %d.\r\n", page);
        return LOG_OK;
    }
    
    /* 拼接当前页的日志内容 */
    for (int i = start_idx; i < end_idx; i++) {
        int len = strlen(lines[i]);
        if (offset + len + 2 < max_len - 1) {
            strcpy(buf + offset, lines[i]);
            offset += len;
            buf[offset++] = '\r';
            buf[offset++] = '\n';
        }
    }
    
    buf[offset] = '\0';
    
    if (offset == 0) {
        strncpy(buf, "No log available.\r\n", max_len - 1);
        buf[max_len - 1] = '\0';
    }
    
    return LOG_OK;
}

/**
 * @brief 清除日志
 */
int xg_log_clear(void)
{
    unlink(LOG_FILE_PATH);
    xg_log(LOG_INFO, LOG_SRC_SYSTEM, "Log cleared");
    return LOG_OK;
}


/* ---- core/src/xg1x2_config.c ---- */

/**
 * @file xg1x2_config.c
 * @brief 配置管理实现
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/stat.h>
#include <time.h>

#include "../inc/xg1x2_config.h"
#include "../inc/xg1x2_common.h"
#include "../../driver/inc/xg1x2_gpio.h"

/* 全局配置 */
/* 用户数据库文件 */
#define USER_FILE  XG1X2_CONFIG_DIR "/users"
static xg_device_config_t g_config;
static xg_device_info_t g_dev_info;
static xg_switch_status_t g_switch_status;
static pthread_mutex_t g_config_mutex = PTHREAD_MUTEX_INITIALIZER;
static int g_config_loaded = 0;

/* 默认设备信息（UBoot env 存在时会被覆盖） */
static const xg_device_info_t g_default_dev_info = {
    .model = "XG1X2-RM-1x2",
    .hw_version = "1.0",
    .sw_version = "1.0.0",
    .boot_version = "1.0.0",
    .serial = "XG1X2-DEFAULT-001",
    .mac = "00:11:22:33:44:55",
    .manufacturer = "",
    .uptime = 0,
};

/* 默认配置 */
static const xg_device_config_t g_default_config = {
    .ip = "192.168.5.88",
    .netmask = "255.255.255.0",
    .gateway = "192.168.5.1",
    .hostname = "Micas",
    .telnet_enabled = 0,
    .ssh_enabled = 1,
    .log_enabled = 1,
    .snmp_port = 161,
    .snmp_version = "v2c",
    .snmp_community = "public",
    .snmp_trap_port = 162,
    .syslog_port = 514,
    .ntp_server = "pool.ntp.org",
    .timezone = "Asia/Shanghai",
};

/**
 * @brief 初始化配置模块
 */
static int config_module_init(void)
{
    if (g_config_loaded) {
        return XG_OK;
    }

    memcpy(&g_config, &g_default_config, sizeof(g_config));
    memcpy(&g_dev_info, &g_default_dev_info, sizeof(g_dev_info));

    g_switch_status.current_port = 1;
    g_switch_status.switch_count = 0;
    g_switch_status.last_switch_time = 0;

    g_config_loaded = 1;
    return XG_OK;
}

/**
 * @brief 读取 UBoot 环境变量（通过 fw_printenv 命令）
 * @param key 环境变量名
 * @param buf 输出缓冲区
 * @param buflen 缓冲区长度
 * @return 0=成功，-1=失败
 */
static int read_uboot_env(const char *key, char *buf, int buflen)
{
    if (!key || !buf || buflen <= 0) return -1;
    buf[0] = '\0';

    char cmd[128];
    snprintf(cmd, sizeof(cmd), "fw_printenv %s 2>/dev/null", key);

    FILE *fp = popen(cmd, "r");
    if (!fp) return -1;

    char line[256] = {0};
    char *out = fgets(line, sizeof(line), fp);
    int ret = -1;

    if (out) {
        /* fw_printenv 输出格式: key=value */
        char *eq = strchr(line, '=');
        if (eq) {
            int len = strlen(eq + 1);
            while (len > 0 && (eq[len] == '\n' || eq[len] == '\r' || eq[len] == ' ')) len--;
            int copylen = (len < buflen - 1) ? len : buflen - 1;
            strncpy(buf, eq + 1, copylen);
            buf[copylen] = '\0';
            ret = 0;
        }
    }
    pclose(fp);
    return ret;
}

/**
 * @brief 从 UBoot 环境变量获取设备信息
 * 通过 fw_printenv 读取 UBoot env 分区中的 product_model / product_sn
 */
static void load_device_info_from_env(void)
{
    char val[64];

    if (read_uboot_env("product_model", val, sizeof(val)) == 0 && val[0]) {
        XG_STRCPY(g_dev_info.model, val);
    }

    if (read_uboot_env("product_sn", val, sizeof(val)) == 0 && val[0]) {
        XG_STRCPY(g_dev_info.serial, val);
    }

    if (read_uboot_env("hw_version", val, sizeof(val)) == 0 && val[0]) {
        XG_STRCPY(g_dev_info.hw_version, val);
    }

    if (read_uboot_env("sw_version", val, sizeof(val)) == 0 && val[0]) {
        XG_STRCPY(g_dev_info.sw_version, val);
    }

    if (read_uboot_env("boot_version", val, sizeof(val)) == 0 && val[0]) {
        XG_STRCPY(g_dev_info.boot_version, val);
    }
}

/**
 * @brief 确保配置目录存在
 */
static int config_mkdir(void)
{
    mkdir(XG1X2_CONFIG_DIR, 0755);
    mkdir(XG_LOG_DIR, 0755);
    mkdir(XG1X2_RUN_DIR, 0755);
    return XG_OK;
}

/**
 * @brief 保存配置到JSON文件
 */
static int config_save_to_file(void)
{
    printf("[Config] Saving: hostname='%s' ip='%s' switch_port=%d\n",
           g_config.hostname, g_config.ip, g_switch_status.current_port);

    FILE *fp = fopen(XG1X2_CONFIG_FILE, "w");
    if (!fp) {
        return XG_ERR;
    }

    fprintf(fp, "{\n");
    fprintf(fp, "  \"ip\": \"%s\",\n", g_config.ip);
    fprintf(fp, "  \"netmask\": \"%s\",\n", g_config.netmask);
    fprintf(fp, "  \"gateway\": \"%s\",\n", g_config.gateway);
    fprintf(fp, "  \"hostname\": \"%s\",\n", g_config.hostname);
    fprintf(fp, "  \"telnet_enabled\": %d,\n", g_config.telnet_enabled);
    fprintf(fp, "  \"ssh_enabled\": %d,\n", g_config.ssh_enabled);
    fprintf(fp, "  \"log_enabled\": %d,\n", g_config.log_enabled);
    fprintf(fp, "  \"snmp_port\": %d,\n", g_config.snmp_port);
    fprintf(fp, "  \"snmp_version\": \"%s\",\n", g_config.snmp_version);
    fprintf(fp, "  \"snmp_community\": \"%s\",\n", g_config.snmp_community);
    fprintf(fp, "  \"snmp_trap_port\": %d,\n", g_config.snmp_trap_port);
    fprintf(fp, "  \"syslog_port\": %d,\n", g_config.syslog_port);
    fprintf(fp, "  \"ntp_server\": \"%s\",\n", g_config.ntp_server);
    fprintf(fp, "  \"timezone\": \"%s\",\n", g_config.timezone);
    fprintf(fp, "  \"switch_port\": %d,\n", g_switch_status.current_port);
    fprintf(fp, "  \"switch_count\": %d\n", g_switch_status.switch_count);
    fprintf(fp, "}\n");

    fclose(fp);
    return XG_OK;
}

/**
 * @brief 从JSON文件加载配置
 */
static int config_load_from_file(void)
{
    FILE *fp = fopen(XG1X2_CONFIG_FILE, "r");
    if (!fp) {
        /* 文件不存在，使用默认配置，并保存 */
        return config_save_to_file();
    }

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;

        if (strncmp(p, "\"ip\"", 4) == 0) {
            sscanf(p, "\"ip\": \"%[^\"]\"", g_config.ip);
        } else if (strncmp(p, "\"netmask\"", 9) == 0) {
            sscanf(p, "\"netmask\": \"%[^\"]\"", g_config.netmask);
        } else if (strncmp(p, "\"gateway\"", 9) == 0) {
            sscanf(p, "\"gateway\": \"%[^\"]\"", g_config.gateway);
        } else if (strncmp(p, "\"hostname\"", 10) == 0) {
            sscanf(p, "\"hostname\": \"%[^\"]\"", g_config.hostname);
        } else if (strncmp(p, "\"telnet_enabled\"", 15) == 0) {
            sscanf(p, "\"telnet_enabled\": %d", &g_config.telnet_enabled);
        } else if (strncmp(p, "\"ssh_enabled\"", 12) == 0) {
            sscanf(p, "\"ssh_enabled\": %d", &g_config.ssh_enabled);
        } else if (strncmp(p, "\"log_enabled\"", 12) == 0) {
            sscanf(p, "\"log_enabled\": %d", &g_config.log_enabled);
        } else if (strncmp(p, "\"switch_port\"", 13) == 0) {
            sscanf(p, "\"switch_port\": %d", &g_switch_status.current_port);
        } else if (strncmp(p, "\"switch_count\"", 14) == 0) {
            sscanf(p, "\"switch_count\": %d", &g_switch_status.switch_count);
        } else if (strncmp(p, "\"snmp_port\"", 11) == 0) {
            sscanf(p, "\"snmp_port\": %d", &g_config.snmp_port);
        } else if (strncmp(p, "\"snmp_version\"", 14) == 0) {
            sscanf(p, "\"snmp_version\": \"%[^\"]\"", g_config.snmp_version);
        } else if (strncmp(p, "\"snmp_community\"", 16) == 0) {
            sscanf(p, "\"snmp_community\": \"%[^\"]\"", g_config.snmp_community);
        } else if (strncmp(p, "\"snmp_trap_port\"", 15) == 0) {
            sscanf(p, "\"snmp_trap_port\": %d", &g_config.snmp_trap_port);
        } else if (strncmp(p, "\"syslog_port\"", 13) == 0) {
            sscanf(p, "\"syslog_port\": %d", &g_config.syslog_port);
        } else if (strncmp(p, "\"ntp_server\"", 12) == 0) {
            sscanf(p, "\"ntp_server\": \"%[^\"]\"", g_config.ntp_server);
        } else if (strncmp(p, "\"timezone\"", 9) == 0) {
            sscanf(p, "\"timezone\": \"%[^\"]\"", g_config.timezone);
        }
    }

    fclose(fp);
    return XG_OK;
}

/**
 * @brief 加载配置
 */
int xg_config_load(void)
{
    pthread_mutex_lock(&g_config_mutex);

    config_module_init();
    load_device_info_from_env();
    config_mkdir();
    config_load_from_file();
    xg_config_load_users();  /* 加载本地用户数据库 */

    /* x86模式下：光路状态从配置文件读取 */
#if XG_ARCH_X86
    /* g_switch_status.current_port 已在 config_load_from_file 中加载 */
#endif

    pthread_mutex_unlock(&g_config_mutex);

    return XG_OK;
}

/**
 * @brief 保存配置到内存
 */
int xg_config_save(void)
{
    int ret;

    pthread_mutex_lock(&g_config_mutex);
    ret = config_save_to_file();
    pthread_mutex_unlock(&g_config_mutex);

    return ret;
}

/**
 * @brief 刷写配置到磁盘
 */
int xg_config_flush(void)
{
    return xg_config_save();
}

/**
 * @brief 获取配置指针
 */
xg_device_config_t* xg_config_get(void)
{
    return &g_config;
}

/**
 * @brief 设置IP
 */
int xg_config_set_ip(const char *ip, const char *netmask, const char *gateway)
{
    if (!ip || !netmask || !gateway) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);
    XG_STRCPY(g_config.ip, ip);
    XG_STRCPY(g_config.netmask, netmask);
    XG_STRCPY(g_config.gateway, gateway);
    pthread_mutex_unlock(&g_config_mutex);

    return XG_OK;
}

/**
 * @brief 设置主机名
 */
int xg_config_set_hostname(const char *hostname)
{
    if (!hostname) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);
    XG_STRCPY(g_config.hostname, hostname);
    pthread_mutex_unlock(&g_config_mutex);

    return XG_OK;
}

/**
 * @brief 设置SSH使能
 */
int xg_config_set_ssh(int enable)
{
    pthread_mutex_lock(&g_config_mutex);
    g_config.ssh_enabled = enable ? 1 : 0;
    pthread_mutex_unlock(&g_config_mutex);
    return XG_OK;
}

/**
 * @brief 设置Telnet使能
 */
int xg_config_set_telnet(int enable)
{
    pthread_mutex_lock(&g_config_mutex);
    g_config.telnet_enabled = enable ? 1 : 0;
    pthread_mutex_unlock(&g_config_mutex);
    return XG_OK;
}

/**
 * @brief 设置日志使能
 */
int xg_config_set_log(int enable)
{
    pthread_mutex_lock(&g_config_mutex);
    g_config.log_enabled = enable ? 1 : 0;
    pthread_mutex_unlock(&g_config_mutex);
    return XG_OK;
}

/**
 * @brief 设置SNMP版本
 */
int xg_config_set_snmp_version(const char *version)
{
    if (!version) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);
    XG_STRCPY(g_config.snmp_version, version);
    pthread_mutex_unlock(&g_config_mutex);
    return XG_OK;
}

/**
 * @brief 设置SNMP Trap目标
 */
int xg_config_set_snmp_trap(int idx, const char *addr, int port)
{
    if (idx < 0 || idx >= 3 || !addr) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);
    snprintf(g_config.snmp_trap_addr[idx], sizeof(g_config.snmp_trap_addr[idx]),
             "%s:%d", addr, port);
    pthread_mutex_unlock(&g_config_mutex);
    return XG_OK;
}

/**
 * @brief 设置Syslog目标
 */
int xg_config_set_syslog(int idx, const char *addr, int port)
{
    if (idx < 0 || idx >= 3 || !addr) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);
    snprintf(g_config.syslog_addr[idx], sizeof(g_config.syslog_addr[idx]),
             "%s:%d", addr, port);
    pthread_mutex_unlock(&g_config_mutex);
    return XG_OK;
}

/**
 * @brief 设置NTP服务器
 */
int xg_config_set_ntp(const char *server)
{
    if (!server) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);
    XG_STRCPY(g_config.ntp_server, server);
    pthread_mutex_unlock(&g_config_mutex);
    return XG_OK;
}

/**
 * @brief 设置时区
 */
int xg_config_set_timezone(const char *timezone)
{
    if (!timezone) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);
    XG_STRCPY(g_config.timezone, timezone);
    pthread_mutex_unlock(&g_config_mutex);
    return XG_OK;
}

/**
 * @brief 恢复出厂设置
 */
int xg_config_restore(void)
{
    pthread_mutex_lock(&g_config_mutex);

    memcpy(&g_config, &g_default_config, sizeof(g_config));

    g_switch_status.current_port = 1;
    g_switch_status.switch_count = 0;
    g_switch_status.last_switch_time = 0;

    pthread_mutex_unlock(&g_config_mutex);

    /* 删除配置文件，触发重新初始化 */
    unlink(XG1X2_CONFIG_FILE);
    unlink(XG1X2_PASSWD_FILE);
    unlink(USER_FILE);

    return XG_OK;
}

/**
 * @brief 获取设备信息
 */
int xg_config_get_dev_info(xg_device_info_t *info)
{
    if (!info) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);

    memcpy(info, &g_dev_info, sizeof(*info));
    info->uptime = time(NULL);

    pthread_mutex_unlock(&g_config_mutex);

    return XG_OK;
}

/**
 * @brief 获取光路状态
 * x86: 从内存状态读取（由xg_biz_switch_get间接从config读取）
 * ARM: 从GPIO读取真实硬件状态
 */
int xg_config_get_switch_status(xg_switch_status_t *status)
{
    if (!status) {
        return XG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_config_mutex);

#if XG_ARCH_ARM
    /* ARM真实硬件：从GPIO读取 */
    g_switch_status.current_port = xg_gpio_switch_get();
#endif
    /* x86: g_switch_status.current_port 已在config_load_from_file或xg_config_update_switch_status中维护 */

    memcpy(status, &g_switch_status, sizeof(*status));

    pthread_mutex_unlock(&g_config_mutex);

    return XG_OK;
}

/**
 * @brief 更新光路状态
 */
int xg_config_update_switch_status(int port)
{
    pthread_mutex_lock(&g_config_mutex);

    g_switch_status.current_port = port;
    g_switch_status.switch_count++;
    g_switch_status.last_switch_time = time(NULL);

    pthread_mutex_unlock(&g_config_mutex);

    return XG_OK;
}

/* ============================================
 * 密码管理
 * ============================================ */

/**
 * @brief 获取特权模式密码（明文）
 * @return 0成功, 负值失败
 */
int xg_config_get_password(char *pwd, int pwd_len)
{
    FILE *fp;
    char line[64];

    if (!pwd || pwd_len <= 0) {
        return XG_ERR_INVALID_PARAM;
    }

    fp = fopen(XG1X2_PASSWD_FILE, "r");
    if (!fp) {
        /* 密码文件不存在，返回默认密码 */
        if (pwd_len > 0) {
            snprintf(pwd, pwd_len, "admin");
        }
        return XG_OK;
    }

    if (fgets(line, sizeof(line), fp)) {
        /* 去掉换行符 */
        int len = strlen(line);
        while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) {
            line[--len] = '\0';
        }
        snprintf(pwd, pwd_len, "%s", line);
    } else {
        snprintf(pwd, pwd_len, "admin");
    }

    fclose(fp);
    return XG_OK;
}

/**
 * @brief 设置特权模式密码（明文）
 * @return 0成功, 负值失败
 */
int xg_config_set_password(const char *pwd)
{
    FILE *fp;

    if (!pwd) {
        return XG_ERR_INVALID_PARAM;
    }

    fp = fopen(XG1X2_PASSWD_FILE, "w");
    if (!fp) {
        return XG_ERR;
    }

    fprintf(fp, "%s", pwd);
    fclose(fp);

    return XG_OK;
}

/**
 * @brief 验证特权模式密码
 * @return 0成功(密码正确), 负值失败
 */
int xg_config_check_password(const char *input_pwd)
{
    char stored_pwd[64];

    if (!input_pwd) {
        return XG_ERR_INVALID_PARAM;
    }

    xg_config_get_password(stored_pwd, sizeof(stored_pwd));

    if (strcmp(stored_pwd, input_pwd) == 0) {
        return XG_OK;
    }

    return XG_ERR_AUTH_FAILED;
}

/**
 * @brief 重置特权模式密码为默认密码
 */
int xg_config_reset_password(void)
{
    return xg_config_set_password("admin");
}

/* ============================================
 * 本地用户账户数据库
 * ============================================ */

/* 用户表（运行时） */
static xg_user_t g_users[XG_MAX_USERS];
static int       g_user_count = 0;
static pthread_mutex_t g_user_mutex = PTHREAD_MUTEX_INITIALIZER;


/**
 * @brief 计算密码 SHA256 hash（简单实现：直接存明文+前缀用于演示）
 *
 * 生产环境建议：用 openssl EVP 或 mbedtls 库计算 SHA256。
 * 这里用简化版：存储 "sha256:<hex>" 格式。
 */
static int password_hash(const char *password, char *hash_out, int hash_len)
{
    if (!password || !hash_out || hash_len < 80) {
        return -1;
    }

    /* 简化实现：存明文（生产环境应改为 SHA256）
     * 用 $1$ 前缀标记，便于以后升级到真实 hash */
    snprintf(hash_out, hash_len, "$1$%s", password);
    return 0;
}

static int password_verify(const char *password, const char *stored_hash)
{
    if (!password || !stored_hash) return 0;

    /* 前缀 $1$ = 简化 hash（明文存储，测试用）*/
    if (strncmp(stored_hash, "$1$", 3) == 0) {
        const char *stored_pwd = stored_hash + 3;
        return strcmp(password, stored_pwd) == 0;
    }
    /* TODO: 真实 SHA256 校验 */
    return strcmp(password, stored_hash) == 0;
}

/**
 * @brief 加载用户数据库
 */
int xg_config_load_users(void)
{
    pthread_mutex_lock(&g_user_mutex);

    FILE *fp = fopen(USER_FILE, "r");
    if (!fp) {
        /* 出厂默认：只有 root */
                /* root: priv=15, direct to privilege mode */
        strncpy(g_users[0].username, "root", sizeof(g_users[0].username) - 1);
        password_hash("root", g_users[0].password_hash, sizeof(g_users[0].password_hash));
        g_users[0].privilege = 15;
        g_users[0].active = 1;
        /* operator: priv=5, user mode on login, need priv-pass to elevate */
        strncpy(g_users[1].username, "operator", sizeof(g_users[1].username) - 1);
        password_hash("operator", g_users[1].password_hash, sizeof(g_users[1].password_hash));
        g_users[1].privilege = 5;
        g_users[1].active = 1;
        g_user_count = 2;
        pthread_mutex_unlock(&g_user_mutex);
        printf("[Config] No user file found, creating default: root(priv=15), operator(priv=5)\n");
        return xg_config_save_users();
        return xg_config_save_users();  /* 写入文件 */
    }

    char line[256];
    g_user_count = 0;
    memset(g_users, 0, sizeof(g_users));

    while (fgets(line, sizeof(line), fp) && g_user_count < XG_MAX_USERS) {
        int len = strlen(line);
        if (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) {
            line[--len] = '\0';
            if (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) line[--len] = '\0';
        }
        if (line[0] == '#' || line[0] == '\0') continue;

        /* 格式: username|privilege|active|password_hash */
        char *tok[4] = {0};
        int t = 0;
        char *p = line;
        while (*p && t < 4) {
            while (*p == '|') p++;
            tok[t++] = p;
            while (*p && *p != '|') p++;
            if (*p) *p++ = '\0';
        }
        if (t < 4 || !tok[0][0]) continue;

        xg_user_t *u = &g_users[g_user_count];
        strncpy(u->username, tok[0], sizeof(u->username) - 1);
        u->privilege = atoi(tok[1]);
        u->active = atoi(tok[2]);
        strncpy(u->password_hash, tok[3], sizeof(u->password_hash) - 1);
        g_user_count++;
    }
    fclose(fp);
    pthread_mutex_unlock(&g_user_mutex);
    printf("[Config] Loaded %d users\n", g_user_count);
    return 0;
}

/**
 * @brief 保存用户数据库
 */
int xg_config_save_users(void)
{
    pthread_mutex_lock(&g_user_mutex);

    FILE *fp = fopen(USER_FILE, "w");
    if (!fp) {
        pthread_mutex_unlock(&g_user_mutex);
        return -1;
    }

    fprintf(fp, "# username | privilege | active | password_hash\n");
    for (int i = 0; i < g_user_count; i++) {
        if (!g_users[i].active) continue;
        fprintf(fp, "%s|%d|%d|%s\n",
                g_users[i].username,
                g_users[i].privilege,
                g_users[i].active,
                g_users[i].password_hash);
    }
    fclose(fp);
    pthread_mutex_unlock(&g_user_mutex);
    return 0;
}

const xg_user_t* xg_config_find_user(const char *username)
{
    if (!username) return NULL;
    pthread_mutex_lock(&g_user_mutex);
    for (int i = 0; i < g_user_count; i++) {
        if (g_users[i].active && strcmp(g_users[i].username, username) == 0) {
            pthread_mutex_unlock(&g_user_mutex);
            return &g_users[i];
        }
    }
    pthread_mutex_unlock(&g_user_mutex);
    return NULL;
}

int xg_config_get_user_privilege(const char *username)
{
    const xg_user_t *u = xg_config_find_user(username);
    return u ? u->privilege : -1;
}

int xg_config_check_user(const char *username, const char *password)
{
    if (!username || !password) return -1;

    const xg_user_t *u = xg_config_find_user(username);
    if (!u || !u->active) return -1;

    if (password_verify(password, u->password_hash)) {
        return u->privilege;
    }
    return -1;
}

int xg_config_add_user(const char *username, const char *password, int privilege)
{
    if (!username || !password || privilege < 0 || privilege > 15) {
        return -1;
    }

    pthread_mutex_lock(&g_user_mutex);

    /* 检查是否已存在 */
    int found = -1;
    for (int i = 0; i < g_user_count; i++) {
        if (g_users[i].active && strcmp(g_users[i].username, username) == 0) {
            found = i;
            break;
        }
    }

    if (found >= 0) {
        /* 更新已存在用户 */
        password_hash(password, g_users[found].password_hash,
                      sizeof(g_users[found].password_hash));
        g_users[found].privilege = privilege;
        g_users[found].active = 1;
        pthread_mutex_unlock(&g_user_mutex);
        printf("[Config] Updated user: %s (priv=%d)\n", username, privilege);
        xg_config_save_users();
        return 0;
    }

    /* 新增 */
    if (g_user_count >= XG_MAX_USERS) {
        pthread_mutex_unlock(&g_user_mutex);
        return -1;
    }

    xg_user_t *u = &g_users[g_user_count];
    strncpy(u->username, username, sizeof(u->username) - 1);
    password_hash(password, u->password_hash, sizeof(u->password_hash));
    u->privilege = privilege;
    u->active = 1;
    g_user_count++;

    pthread_mutex_unlock(&g_user_mutex);
    printf("[Config] Added user: %s (priv=%d)\n", username, privilege);
    xg_config_save_users();
    return 0;
}

int xg_config_del_user(const char *username)
{
    if (!username) return -1;

    pthread_mutex_lock(&g_user_mutex);
    for (int i = 0; i < g_user_count; i++) {
        if (g_users[i].active && strcmp(g_users[i].username, username) == 0) {
            /* 不真正删除，只标记 inactive（保留用户记录位置）*/
            g_users[i].active = 0;
            pthread_mutex_unlock(&g_user_mutex);
            printf("[Config] Deleted user: %s\n", username);
            xg_config_save_users();
            return 0;
        }
    }
    pthread_mutex_unlock(&g_user_mutex);
    return -1;
}

int xg_config_reset_user(const char *username)
{
    if (!username) return -1;

    pthread_mutex_lock(&g_user_mutex);
    for (int i = 0; i < g_user_count; i++) {
        if (g_users[i].active && strcmp(g_users[i].username, username) == 0) {
            password_hash(username, g_users[i].password_hash,
                         sizeof(g_users[i].password_hash));
            pthread_mutex_unlock(&g_user_mutex);
            printf("[Config] Reset user: %s -> %s\n", username, username);
            xg_config_save_users();
            return 0;
        }
    }
    pthread_mutex_unlock(&g_user_mutex);
    return -1;
}
int xg_config_list_users(xg_user_t *users, int max)
{
    if (!users) return 0;
    pthread_mutex_lock(&g_user_mutex);
    int n = 0;
    for (int i = 0; i < g_user_count && n < max; i++) {
        if (g_users[i].active) {
            memcpy(&users[n], &g_users[i], sizeof(xg_user_t));
            n++;
        }
    }
    pthread_mutex_unlock(&g_user_mutex);
    return n;
}


/* ---- core/src/xg1x2_vlan.c ---- */

/*
 * xg1x2_vlan.c - VLAN (802.1Q) 实现
 *
 * 功能：
 *   - VLAN 创建/删除/修改
 *   - 端口 VLAN 成员配置 (Access/Trunk/Hybrid)
 *   - PVID (端口默认 VLAN) 设置
 *   - 与 Linux 网络栈对接 (ip link commands)
 *
 * x86 模拟模式：仅存储配置，不实际操作网络接口
 * ARM 真实模式：通过 ioctl 或 ip link 命令操作 VLAN
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <pthread.h>
#include <errno.h>

#include "xg1x2_common.h"
#include "xg1x2_config.h"
#include "xg1x2_log.h"

/*==============================================
 * 全局变量
 *==============================================*/

static xg_vlan_config_t    g_vlan;
static pthread_mutex_t      g_vlan_mutex = PTHREAD_MUTEX_INITIALIZER;
static int                  g_vlan_initialized = 0;

#define VLAN_CFG_FILE  "/mnt/UDISK/param/vlan.json"

/*==============================================
 * 前向声明
 *==============================================*/
static int xg_vlan_load_unlocked(void);

/*==============================================
 * 初始化
 *==============================================*/

void xg_vlan_init(void)
{
    pthread_mutex_lock(&g_vlan_mutex);
    if (g_vlan_initialized) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return;
    }

    memset(&g_vlan, 0, sizeof(g_vlan));
    g_vlan.enabled   = 1;
    g_vlan.port_mode = 0;  /* Hybrid 模式 (默认) */
    g_vlan.mgmt_vid  = 1;  /* 管理端口默认在 VLAN 1 */
    g_vlan.num_vlans = 0;

    /* 默认创建 VLAN 1 (未标记) */
    g_vlan.entries[0].vid    = 1;
    snprintf(g_vlan.entries[0].name, sizeof(g_vlan.entries[0].name), "default");
    g_vlan.entries[0].port_mask    = 0x07; /* mgmt0 + port1 + port2 均为成员 */
    g_vlan.entries[0].tagged_mask   = 0x00; /* 全部 Untagged */
    g_vlan.entries[0].pvid         = 1;
    g_vlan.entries[0].active      = 1;
    g_vlan.num_vlans = 1;

    /* 从文件加载已保存的配置（不使用锁，已持有） */
    xg_vlan_load_unlocked();

    g_vlan_initialized = 1;
    pthread_mutex_unlock(&g_vlan_mutex);
}

/*==============================================
 * 持久化
 *==============================================*/

int xg_vlan_save(void)
{
    pthread_mutex_lock(&g_vlan_mutex);

    FILE *fp = fopen(VLAN_CFG_FILE, "w");
    if (!fp) {
        xg_log(XG_LOG_ERROR, LOG_SOURCE_CONFIG, "Failed to save VLAN config: %s",
               strerror(errno));
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR;
    }

    fprintf(fp, "{\n");
    fprintf(fp, "  \"enabled\": %d,\n",    g_vlan.enabled);
    fprintf(fp, "  \"port_mode\": %d,\n",  g_vlan.port_mode);
    fprintf(fp, "  \"mgmt_vid\": %d,\n",   g_vlan.mgmt_vid);
    fprintf(fp, "  \"num_vlans\": %d,\n",  g_vlan.num_vlans);
    fprintf(fp, "  \"entries\": [\n");

    for (int i = 0; i < g_vlan.num_vlans; i++) {
        xg_vlan_entry_t *e = &g_vlan.entries[i];
        fprintf(fp, "    {\"vid\":%d,\"name\":\"%s\",\"port_mask\":%d,",
                e->vid, e->name, e->port_mask);
        fprintf(fp, "\"tagged_mask\":%d,\"pvid\":%d,\"active\":%d}%s\n",
                e->tagged_mask, e->pvid, e->active,
                (i < g_vlan.num_vlans - 1) ? "," : "");
    }

    fprintf(fp, "  ]\n}\n");
    fclose(fp);

    pthread_mutex_unlock(&g_vlan_mutex);
    xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "VLAN config saved");
    return XG_OK;
}

/* xg_vlan_load_unlocked: 不加锁（调用者持有 g_vlan_mutex 时使用） */
static int xg_vlan_load_unlocked(void)
{
    FILE *fp = fopen(VLAN_CFG_FILE, "r");
    if (!fp) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR;  /* 文件不存在，正常现象 */
    }

    char content[4096];
    size_t r = fread(content, 1, sizeof(content) - 1, fp);
    fclose(fp);
    if (r == 0) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR;
    }
    content[r] = '\0';

    /* 简单文本解析 */
    char *p = content;

    #define EXTRACT_INT(field) do { \
        char *_pp = strstr(p, "\"" #field "\""); \
        if (_pp) { \
            char *_q = strchr(_pp, ':'); \
            if (_q) { g_vlan.field = atoi(_q + 1); p = _q; } \
        } \
    } while(0)

    EXTRACT_INT(enabled);
    EXTRACT_INT(port_mode);
    EXTRACT_INT(mgmt_vid);
    EXTRACT_INT(num_vlans);

    /* 解析 entries */
    char *ep = strstr(content, "\"entries\"");
    if (ep) {
        int count = 0;
        char *entry_p = ep;
        while (count < XG_VLAN_MAX_ENTRIES) {
            char *next_e = strchr(entry_p, '{');
            if (!next_e) break;
            char *end_e  = strchr(next_e, '}');
            if (!end_e) break;

            xg_vlan_entry_t e = {0};
            char seg[256];
            int seg_len = (end_e - next_e + 1 > 255) ? 255 : (int)(end_e - next_e + 1);
            memcpy(seg, next_e, seg_len);
            seg[seg_len] = '\0';

            char *vp = seg;
            #define VLAN_EXTRACT(field, var) do { \
                char *_ff = strstr(vp, "\"" #field "\""); \
                if (_ff) { \
                    char *_fv = strchr(_ff, ':'); \
                    if (_fv) { var = atoi(_fv + 1); } \
                } \
            } while(0)
            #define VLAN_EXTRACT_STR(field, var, len) do { \
                char *_ff = strstr(vp, "\"" #field "\""); \
                if (_ff) { \
                    char *_fv = strchr(_ff, ':'); \
                    if (_fv) { \
                        char *_fs = strchr(_fv + 1, '\"'); \
                        if (_fs) { \
                            char *_fe = strchr(_fs + 1, '\"'); \
                            if (_fe && _fe > _fs + 1) { \
                                int _ll = (_fe - _fs - 1); \
                                if (_ll > len - 1) _ll = len - 1; \
                                memcpy(var, _fs + 1, _ll); \
                            } \
                        } \
                    } \
                } \
            } while(0)

            VLAN_EXTRACT(vid,      e.vid);
            VLAN_EXTRACT_STR(name,  e.name, sizeof(e.name));
            VLAN_EXTRACT(port_mask,  e.port_mask);
            VLAN_EXTRACT(tagged_mask, e.tagged_mask);
            VLAN_EXTRACT(pvid,      e.pvid);
            VLAN_EXTRACT(active,   e.active);

            if (e.vid > 0 && e.vid <= XG_VLAN_MAX_ID) {
                g_vlan.entries[count++] = e;
            }

            entry_p = end_e + 1;
        }
        g_vlan.num_vlans = count;
    }

    return XG_OK;
}

/* xg_vlan_load: 公共接口，加锁后调用 unlocked 版本 */
int xg_vlan_load(void)
{
    pthread_mutex_lock(&g_vlan_mutex);
    int ret = xg_vlan_load_unlocked();
    pthread_mutex_unlock(&g_vlan_mutex);
    return ret;
}

/*==============================================
 * 查询
 *==============================================*/

xg_vlan_config_t *xg_vlan_get_config(void)
{
    return &g_vlan;
}

/* 根据 VID 查找 VLAN */
xg_vlan_entry_t *xg_vlan_find(uint8_t vid)
{
    for (int i = 0; i < g_vlan.num_vlans; i++) {
        if (g_vlan.entries[i].vid == vid && g_vlan.entries[i].active)
            return &g_vlan.entries[i];
    }
    return NULL;
}

/*==============================================
 * 添加/删除 VLAN
 *==============================================*/

int xg_vlan_create(uint8_t vid, const char *name)
{
    pthread_mutex_lock(&g_vlan_mutex);

    if (vid == 0 || vid > XG_VLAN_MAX_ID) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR_INVALID_PARAM;
    }
    if (xg_vlan_find(vid)) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR_ALREADY_EXISTS;  /* VID 已存在 */
    }
    if (g_vlan.num_vlans >= XG_VLAN_MAX_ENTRIES) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR_NO_MEMORY;
    }

    xg_vlan_entry_t *e = &g_vlan.entries[g_vlan.num_vlans];
    memset(e, 0, sizeof(*e));
    e->vid   = vid;
    e->pvid  = vid;
    e->active = 1;
    if (name && name[0]) {
        strncpy(e->name, name, sizeof(e->name) - 1);
    } else {
        snprintf(e->name, sizeof(e->name), "VLAN%d", vid);
    }

    g_vlan.num_vlans++;
    pthread_mutex_unlock(&g_vlan_mutex);

    xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "VLAN %d (%s) created", vid, e->name);
    return XG_OK;
}

int xg_vlan_delete(uint8_t vid)
{
    pthread_mutex_lock(&g_vlan_mutex);

    if (vid == 1) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR_OP_NOT_ALLOWED;  /* 不能删除默认 VLAN 1 */
    }

    int found = -1;
    for (int i = 0; i < g_vlan.num_vlans; i++) {
        if (g_vlan.entries[i].vid == vid) {
            found = i;
            break;
        }
    }

    if (found < 0) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR_NOT_FOUND;
    }

    /* 移除该条目，后面的向前移动 */
    for (int i = found; i < g_vlan.num_vlans - 1; i++) {
        g_vlan.entries[i] = g_vlan.entries[i + 1];
    }
    g_vlan.num_vlans--;

    pthread_mutex_unlock(&g_vlan_mutex);
    xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "VLAN %d deleted", vid);
    return XG_OK;
}

/*==============================================
 * 端口 VLAN 配置
 *==============================================*/

/*
 * 设置端口 VLAN 成员
 * port: 0=mgmt0, 1=port1, 2=port2
 * mode: 0=Hybrid, 1=Access(un-tagged only), 2=Trunk(tagged)
 * vid:  PVID (Access模式) 或允许的VLAN列表
 */
int xg_vlan_set_port(int port, uint8_t vid, uint8_t mode)
{
    pthread_mutex_lock(&g_vlan_mutex);

    if (port < 0 || port > 2) {
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_ERR_INVALID_PARAM;
    }

    /* 更新所有 VLAN 中该端口的掩码 */
    for (int i = 0; i < g_vlan.num_vlans; i++) {
        xg_vlan_entry_t *e = &g_vlan.entries[i];
        if (mode == 1) {
            /* Access 模式：只属于 PVID VLAN，清除其他成员 */
            if (e->vid == vid) {
                e->port_mask   |= (1 << port);
                e->tagged_mask &= ~(1 << port);  /* 无-tagged */
            } else {
                e->port_mask   &= ~(1 << port);
                e->tagged_mask &= ~(1 << port);
            }
            e->pvid = vid;
        } else if (mode == 2) {
            /* Trunk 模式：允许所有 VLAN Tagged 通过 */
            e->port_mask   |= (1 << port);
            e->tagged_mask |= (1 << port);
            e->pvid = vid;  /* 默认 PVID */
        } else {
            /* Hybrid 模式：加入 VLAN，可选 Tagged/Untagged */
            if (e->vid == vid) {
                e->port_mask |= (1 << port);
                e->tagged_mask &= ~(1 << port); /* 默认为 Untagged */
            }
            e->pvid = vid;
        }
    }

    pthread_mutex_unlock(&g_vlan_mutex);
    xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG,
           "Port %d mode=%d PVID=%d configured", port, mode, vid);
    return XG_OK;
}

/*==============================================
 * Linux 网络栈对接 (ARM 真实模式)
 * 通过 ip link 命令操作 VLAN 接口
 *==============================================*/

#ifdef ARCH_ARM

#include <unistd.h>
#include <sys/wait.h>

static int run_ip_cmd(const char *fmt, ...)
{
    char cmd[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(cmd, sizeof(cmd), fmt, args);
    va_end(args);

    xg_log(XG_LOG_DEBUG, LOG_SOURCE_CONFIG, "Running: %s", cmd);

    int status = system(cmd);
    if (status < 0) {
        xg_log(XG_LOG_ERROR, LOG_SOURCE_CONFIG, "Failed to run: %s", cmd);
        return XG_ERR;
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0)
        return XG_OK;
    return XG_ERR;
}

int xg_vlan_apply(void)
{
    if (!g_vlan.enabled)
        return XG_OK;

    pthread_mutex_lock(&g_vlan_mutex);

    /* 为每个非默认 VLAN 创建 Linux VLAN 接口 */
    for (int i = 1; i < g_vlan.num_vlans; i++) {
        xg_vlan_entry_t *e = &g_vlan.entries[i];
        if (!e->active) continue;

        char ifname[32] = "mgmt0";  /* 管理端口作为父接口 */

        /* 创建 VLAN 接口: ip link add link mgmt0 name mgmt0.N type vlan id N */
        run_ip_cmd("ip link add link %s name %s.%d type vlan id %d",
                    ifname, ifname, e->vid, e->vid);

        /* 设置 UP: ip link set mgmt0.N up */
        run_ip_cmd("ip link set %s.%d up", ifname, e->vid);

        /* 设置 IP (如果有): 这里只设置接口 UP，IP 由 interface mgmt 0 配置决定 */
    }

    pthread_mutex_unlock(&g_vlan_mutex);
    return XG_OK;
}

#else  /* x86 模拟模式 */

int xg_vlan_apply(void)
{
    /* x86 模式下不操作真实网络接口，只记录配置 */
    pthread_mutex_lock(&g_vlan_mutex);
    xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG,
           "VLAN apply (x86 simulation): %d VLANs, %d enabled",
           g_vlan.num_vlans, g_vlan.enabled);
    pthread_mutex_unlock(&g_vlan_mutex);
    return XG_OK;
}

#endif  /* ARCH_ARM */

/*==============================================
 * 业务层接口
 *==============================================*/

int xg_biz_vlan_get(void *buf, int buf_len)
{
    if (!buf || buf_len < (int)sizeof(xg_vlan_config_t))
        return XG_ERR_NO_MEMORY;

    pthread_mutex_lock(&g_vlan_mutex);
    memcpy(buf, &g_vlan, sizeof(g_vlan));
    pthread_mutex_unlock(&g_vlan_mutex);

    return XG_OK;
}

int xg_biz_vlan_set(const void *data, int data_len)
{
    if (!data || data_len < 1)
        return XG_ERR_INVALID_PARAM;

    const char *action = (const char *)data;

    if (strncmp(action, "create:", 7) == 0) {
        uint8_t vid = (uint8_t)atoi(action + 7);
        return xg_vlan_create(vid, NULL);
    }
    if (strncmp(action, "delete:", 7) == 0) {
        uint8_t vid = atoi(action + 7);
        return xg_vlan_delete(vid);
    }
    if (strncmp(action, "enable", 6) == 0) {
        pthread_mutex_lock(&g_vlan_mutex);
        g_vlan.enabled = 1;
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_OK;
    }
    if (strncmp(action, "disable", 7) == 0) {
        pthread_mutex_lock(&g_vlan_mutex);
        g_vlan.enabled = 0;
        pthread_mutex_unlock(&g_vlan_mutex);
        return XG_OK;
    }

    return XG_ERR_INVALID_PARAM;
}


/* ---- core/src/xg1x2_ntp.c ---- */

/**
 * @file xg1x2_ntp.c
 * @brief NTP 时间同步模块实现
 *
 * 实现策略：
 *   - 使用系统自带工具（ntpdate / sntp / chronyc）执行 NTP 同步
 *   - 后台线程定期同步（首次同步后每 10 分钟一次）
 *   - 时区通过 symlink /etc/localtime 实现
 *
 * 依赖（Buildroot 中启用）：
 *   CONFIG_PACKAGE_NTPDATE=y  （推荐，最小）
 *   或 CONFIG_PACKAGE_CHRONY=y
 *   或 CONFIG_PACKAGE_SYSTEMD_TIMESYNCD=y
 */

#define _POSIX_C_SOURCE 199309L
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <sys/time.h>
#include <time.h>
#include <pthread.h>
#include <errno.h>
#include <sys/stat.h>

#include "../inc/xg1x2_ntp.h"
#include "../inc/xg1x2_common.h"
#include "../../log/inc/xg1x2_log.h"

/* ============================================
 * 配置常量
 * ============================================ */
#define NTP_SYNC_INTERVAL_SEC   600   /* 10 分钟同步一次 */
#define NTP_TIMEOUT_SEC         15    /* 单次同步超时 */
#define NTP_RETRY_INTERVAL_SEC  30    /* 失败重试间隔 */
#define NTP_MAX_RETRIES         3

/* ============================================
 * 全局变量
 * ============================================ */
static volatile int      g_ntp_running      = 0;
static pthread_t         g_ntp_thread;
static pthread_mutex_t   g_ntp_mutex       = PTHREAD_MUTEX_INITIALIZER;

static char              g_ntp_server[64]  = "pool.ntp.org";
static char              g_timezone[32]     = "Asia/Tokyo";
static volatile int      g_ntp_enabled      = 1;
static volatile int      g_ntp_synced       = 0;
static int               g_ntp_last_offset  = 0;
static time_t            g_ntp_last_sync_time = 0;
static int               g_ntp_retry_count  = 0;
static volatile xg_ntp_state_t g_ntp_state = XG_NTP_STATE_IDLE;

/* ============================================
 * 内部函数
 * ============================================ */

/**
 * @brief 设置本地时区（通过 /etc/localtime symlink）
 * @param tz 时区名，如 "Asia/Tokyo"、"UTC"
 * @return 0 成功，负值失败
 */
static int set_timezone_internal(const char *tz)
{
    if (!tz || !tz[0]) {
        return XG_ERR_INVALID_PARAM;
    }

    /* 检查时区文件是否存在 */
    char tz_path[128];
    snprintf(tz_path, sizeof(tz_path), "/usr/share/zoneinfo/%s", tz);
    if (access(tz_path, R_OK) != 0) {
        /* 尝试常见变体 */
        snprintf(tz_path, sizeof(tz_path), "/usr/share/zoneinfo/Asia/%s", tz);
        if (access(tz_path, R_OK) != 0) {
            printf("[NTP] Timezone file not found: %s\n", tz);
            return XG_ERR;
        }
    }

    /* 备份原时区链接 */
    rename("/etc/localtime", "/etc/localtime.bak");

    /* 创建新的时区 symlink */
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "ln -sf %s /etc/localtime", tz_path);
    int r = system(cmd);

    if (r == 0) {
        strncpy(g_timezone, tz, sizeof(g_timezone) - 1);
        g_timezone[sizeof(g_timezone) - 1] = '\0';
        printf("[NTP] Timezone set to: %s\n", tz);
        return XG_OK;
    } else {
        /* 恢复备份 */
        rename("/etc/localtime.bak", "/etc/localtime");
        printf("[NTP] Failed to set timezone: %s\n", tz);
        return XG_ERR;
    }
}

/**
 * @brief 执行一次 NTP 同步（调用系统工具）
 * @return 0 成功，负值失败
 *
 * 优先使用 ntpdate，其次使用 sntp，最后尝试 chronyc
 */
static int ntp_sync(void)
{
    char cmd[256];
    int ret = XG_ERR;
    int offset_ms = 0;

    pthread_mutex_lock(&g_ntp_mutex);
    char server[64];
    strncpy(server, g_ntp_server, sizeof(server) - 1);
    server[sizeof(server) - 1] = '\0';
    pthread_mutex_unlock(&g_ntp_mutex);

    printf("[NTP] Syncing with server: %s ...\n", server);

    g_ntp_state = XG_NTP_STATE_SYNCING;

    /*
     * 方法1: ntpdate（最常用，推荐）
     * ntpdate -b <server>   -b 强制步进调整（不用 adjtime）
     * 输出格式: "23 Mar 12:34:56 ntpdate[1234]: step time server offset offset_sec sec"
     */
    printf("[NTP] Trying: ntpdate -b %s\n", server);
    /* 优先用 timeout 限制时间；ntpdate 无响应时用 SIGALRM 超时兜底 */
    /* 停止 chrony 释放 UDP 123 端口，再调用 ntpdate */
    snprintf(cmd, sizeof(cmd),
             "timeout %d bash -c 'pkill -9 chronyd 2>/dev/null; sleep 0.3; ntpdate -b %s' 2>&1 || ntpdate -b %s 2>&1",
             NTP_TIMEOUT_SEC, server, server);
    FILE *fp = popen(cmd, "r");
    if (fp) {
        char line[256] = {0};
        char output[512] = {0};
        while (fgets(line, sizeof(line), fp)) {
            strncat(output, line, sizeof(output) - strlen(output) - 1);
            /* 解析 offset */
            char *p = strstr(line, "offset");
            if (p) {
                double off;
                if (sscanf(p, "offset %lf", &off) == 1) {
                    offset_ms = (int)(off * 1000);
                }
            }
        }
        int status = pclose(fp);
        printf("[NTP] ntpdate output: %s", output);

        if (status == 0) {
            ret = XG_OK;
            printf("[NTP] ntpdate succeeded (offset=%d ms)\n", offset_ms);
        } else {
            printf("[NTP] ntpdate failed (status=%d)\n", WEXITSTATUS(status));
        }
    }

    /*
     * 方法2: sntp（ntpdate 的替代，比 ntpdate 更轻量）
     * 输出格式: "sntp 192.168.1.1
     *           2026-03-23 12:00:00.123456 (+0800 +0.001234567 s)"
     */
    if (ret != XG_OK) {
        printf("[NTP] Trying: sntp %s\n", server);
        snprintf(cmd, sizeof(cmd),
                 "timeout %d sntp %s 2>&1",
                 NTP_TIMEOUT_SEC, server);

        fp = popen(cmd, "r");
        if (fp) {
            char line[256] = {0};
            char output[512] = {0};
            while (fgets(line, sizeof(line), fp)) {
                strncat(output, line, sizeof(output) - strlen(output) - 1);
                /* 解析 offset: (+0800 +0.001234567 s) */
                char *p = strstr(line, "+0.");
                if (!p) p = strstr(line, "-0.");
                if (p) {
                    double off;
                    if (sscanf(p, "%lf s", &off) == 1) {
                        offset_ms = (int)(off * 1000);
                    }
                }
            }
            int status = pclose(fp);
            printf("[NTP] sntp output: %s", output);

            if (status == 0) {
                ret = XG_OK;
                printf("[NTP] sntp succeeded (offset=%d ms)\n", offset_ms);
            } else {
                printf("[NTP] sntp failed (status=%d)\n", WEXITSTATUS(status));
            }
        }
    }

    /*
     * 方法3: chronyc（chrony 套件）
     * chronyd 已在运行则用 chronyc makestep 步进时钟
     * chronyd 未运行则用 chronyd -q 单次模式
     */
    if (ret != XG_OK) {
        /* 用完整 PATH，确保 popen 子 shell 能找到 chronyc */
        printf("[NTP] Trying: chronyc makestep\n");
        snprintf(cmd, sizeof(cmd),
                 "timeout %d bash -c 'PATH=$PATH:/usr/sbin:/sbin chronyc makestep' 2>&1",
                 NTP_TIMEOUT_SEC);

        fp = popen(cmd, "r");
        if (fp) {
            char line[256];
            int step_ok = 0;
            while (fgets(line, sizeof(line), fp)) {
                printf("[NTP] chronyc: %s", line);
                if (strstr(line, "200 OK") || strstr(line, "Step") || strstr(line, "step")) {
                    step_ok = 1;
                }
            }
            int status = pclose(fp);
            if (step_ok || status == 0) {
                ret = XG_OK;
                offset_ms = 0;  /* chronyc 不直接返回 offset */
                printf("[NTP] chronyc makestep succeeded\n");
            } else {
                printf("[NTP] chronyc makestep failed (status=%d)\n", WEXITSTATUS(status));
            }
        }

        /* chronyd -q 单次模式（chronyd 未运行时使用） */
        if (ret != XG_OK) {
            printf("[NTP] Trying: chronyd -q (single-shot)\n");
            snprintf(cmd, sizeof(cmd),
                     "timeout %d bash -c 'PATH=$PATH:/usr/sbin:/sbin /usr/sbin/chronyd -q \'server %s iburst\'' 2>&1",
                     NTP_TIMEOUT_SEC, server);

            fp = popen(cmd, "r");
            if (fp) {
                char line[256];
                while (fgets(line, sizeof(line), fp)) {
                    printf("[NTP] chronyd -q: %s", line);
                }
                int status = pclose(fp);
                if (status == 0) {
                    ret = XG_OK;
                    printf("[NTP] chronyd -q succeeded\n");
                } else {
                    printf("[NTP] chronyd -q failed (status=%d)\n", WEXITSTATUS(status));
                }
            }
        }
    }

    /* 更新状态 */
    if (ret == XG_OK) {
        g_ntp_last_offset = offset_ms;
        g_ntp_last_sync_time = time(NULL);
        g_ntp_synced = 1;
        g_ntp_state  = XG_NTP_STATE_OK;
        g_ntp_retry_count = 0;

        xg_log(XG_LOG_INFO, LOG_SOURCE_SYSTEM,
               "NTP sync OK: server=%s offset=%d ms",
               server, offset_ms);
    } else {
        g_ntp_state = XG_NTP_STATE_FAILED;
        printf("[NTP] All NTP methods failed for server: %s\n", server);
    }

    return ret;
}

/**
 * @brief NTP 后台线程
 */
static void* ntp_thread(void *arg)
{
    (void)arg;
    printf("[NTP] Thread started (interval=%ds)\n", NTP_SYNC_INTERVAL_SEC);

    /* 启动时立即同步一次 */
    ntp_sync();

    while (g_ntp_running) {
        sleep(NTP_SYNC_INTERVAL_SEC);
        if (!g_ntp_running) break;

        pthread_mutex_lock(&g_ntp_mutex);
        int enabled = g_ntp_enabled;
        pthread_mutex_unlock(&g_ntp_mutex);

        if (!enabled) {
            g_ntp_state = XG_NTP_STATE_DISABLED;
            continue;
        }

        int r = ntp_sync();
        if (r != XG_OK) {
            g_ntp_retry_count++;
            printf("[NTP] Sync failed, retry %d/%d\n",
                   g_ntp_retry_count, NTP_MAX_RETRIES);
            if (g_ntp_retry_count >= NTP_MAX_RETRIES) {
                printf("[NTP] Max retries reached, will retry after next interval\n");
                g_ntp_retry_count = 0;
            }
        }
    }

    printf("[NTP] Thread exiting\n");
    return NULL;
}

/* ============================================
 * 公开接口实现
 * ============================================ */

int xg_ntp_init(const char *server, const char *timezone)
{
    pthread_mutex_lock(&g_ntp_mutex);

    if (server && server[0]) {
        strncpy(g_ntp_server, server, sizeof(g_ntp_server) - 1);
        g_ntp_server[sizeof(g_ntp_server) - 1] = '\0';
    }

    if (timezone && timezone[0]) {
        strncpy(g_timezone, timezone, sizeof(g_timezone) - 1);
        g_timezone[sizeof(g_timezone) - 1] = '\0';
    }

    /* 设置时区 */
    set_timezone_internal(g_timezone);

    g_ntp_running = 1;
    g_ntp_enabled = 1;
    g_ntp_state   = XG_NTP_STATE_SYNCING;

    pthread_mutex_unlock(&g_ntp_mutex);

    /* 创建后台同步线程 */
    int ret = pthread_create(&g_ntp_thread, NULL, ntp_thread, NULL);
    if (ret != 0) {
        printf("[NTP] pthread_create() failed: %s\n", strerror(ret));
        g_ntp_running = 0;
        return XG_ERR;
    }

    pthread_detach(g_ntp_thread);
    printf("[NTP] Initialized: server=%s, timezone=%s\n", g_ntp_server, g_timezone);
    return XG_OK;
}

void xg_ntp_stop(void)
{
    g_ntp_running = 0;
    printf("[NTP] Stopped\n");
}

int xg_ntp_sync_once(void)
{
    return ntp_sync();
}

void xg_ntp_set_server(const char *server)
{
    if (!server || !server[0]) return;

    pthread_mutex_lock(&g_ntp_mutex);
    strncpy(g_ntp_server, server, sizeof(g_ntp_server) - 1);
    g_ntp_server[sizeof(g_ntp_server) - 1] = '\0';
    pthread_mutex_unlock(&g_ntp_mutex);

    printf("[NTP] Server set to: %s\n", server);
    /* 立即触发一次同步 */
    ntp_sync();
}

int xg_ntp_set_timezone(const char *tz)
{
    int ret = set_timezone_internal(tz);
    if (ret == XG_OK) {
        xg_log(XG_LOG_INFO, LOG_SOURCE_SYSTEM, "Timezone changed to: %s", tz);
    }
    return ret;
}

void xg_ntp_get_info(xg_ntp_info_t *info)
{
    if (!info) return;

    pthread_mutex_lock(&g_ntp_mutex);
    memset(info, 0, sizeof(xg_ntp_info_t));
    strncpy(info->server, g_ntp_server, sizeof(info->server) - 1);
    strncpy(info->timezone, g_timezone, sizeof(info->timezone) - 1);
    info->enabled         = g_ntp_enabled;
    info->synced          = g_ntp_synced;
    info->interval_sec    = NTP_SYNC_INTERVAL_SEC;
    info->last_offset_ms = g_ntp_last_offset;
    info->last_sync_time  = g_ntp_last_sync_time;
    info->retry_count     = g_ntp_retry_count;
    info->state           = g_ntp_state;
    pthread_mutex_unlock(&g_ntp_mutex);
}

void xg_ntp_enable(int enable)
{
    pthread_mutex_lock(&g_ntp_mutex);
    g_ntp_enabled = enable;
    pthread_mutex_unlock(&g_ntp_mutex);
    printf("[NTP] %s\n", enable ? "Enabled" : "Disabled");
}


/* ---- core/src/xg1x2_biz.c ---- */

/**
 * @file xg1x2_biz.c
 * @brief 业务逻辑实现
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/sysinfo.h>
#include <sys/reboot.h>
#include <linux/reboot.h>

#include "../inc/xg1x2_core.h"
#include "../inc/xg1x2_config.h"
#include "../inc/xg1x2_ntp.h"
#include "../../driver/inc/xg1x2_gpio.h"
#include "../inc/xg1x2_common.h"
#include "../../log/inc/xg1x2_log.h"

/* 日志源定义（如果未在common.h定义）*/
#ifndef LOG_SOURCE_SWITCH
#define LOG_SOURCE_SWITCH LOG_SOURCE_CORE
#endif

/**
 * @brief 光路切换
 * x86: 写入配置文件
 * ARM: 调用GPIO驱动实际操作PD2/PD3
 */
int xg_biz_switch_set(int port)
{
    int ret;

    if (port != 1 && port != 2) {
        return XG_ERR_INVALID_PARAM;
    }

#if XG_ARCH_ARM
    /* ARM：调用GPIO驱动实际操作继电器 */
    ret = xg_gpio_switch_set(port);
    if (ret != XG_OK) {
        xg_log(XG_LOG_ERROR, LOG_SOURCE_SWITCH,
                "Switch to port%d failed: %d", port, ret);
        return ret;
    }
#endif

    /* 更新配置状态（x86和ARM都需要）*/
    xg_config_update_switch_status(port);

    xg_log(XG_LOG_INFO, LOG_SOURCE_SWITCH,
            "Optical switch set to port %d", port);

    return XG_OK;
}

/**
 * @brief 获取当前光路
 * x86: 从配置文件读取
 * ARM: 读取GPIO状态
 */
int xg_biz_switch_get(void)
{
#if XG_ARCH_ARM
    xg_switch_state_t st;
    if (xg_gpio_switch_read(&st) == XG_OK) {
        return (int)st.port;
    }
    return 1; /* 默认光路1 */
#else
    xg_switch_status_t st;
    xg_config_get_switch_status(&st);
    return st.current_port;
#endif
}

/**
 * @brief 获取系统状态
 */
int xg_biz_get_sys_status(xg_sys_status_t *status)
{
    if (!status) {
        return XG_ERR_INVALID_PARAM;
    }

    struct sysinfo si;
    if (sysinfo(&si) != 0) {
        return XG_ERR;
    }

    /* CPU使用率 */
    static unsigned long last_idle = 0, last_total = 0;
    FILE *fp = fopen("/proc/stat", "r");
    if (fp) {
        char line[256];
        if (fgets(line, sizeof(line), fp)) {
            unsigned long user, nice, system, idle, iowait, irq, softirq;
            sscanf(line + 5, "%lu %lu %lu %lu %lu %lu %lu",
                   &user, &nice, &system, &idle, &iowait, &irq, &softirq);

            unsigned long total = user + nice + system + idle + iowait + irq + softirq;
            unsigned long idle_time = idle + iowait;

            if (last_total > 0) {
                unsigned long diff_total = total - last_total;
                unsigned long diff_idle = idle_time - last_idle;
                if (diff_total > 0) {
                    status->cpu_usage = 100.0 * (diff_total - diff_idle) / diff_total;
                }
            }

            last_idle = idle_time;
            last_total = total;
        }
        fclose(fp);
    } else {
        status->cpu_usage = 0.0;
    }

    /* 内存使用 */
    status->mem_total = si.totalram / 1024.0 / 1024.0;
    status->mem_free = si.freeram / 1024.0 / 1024.0;
    status->mem_usage = 100.0 * (status->mem_total - status->mem_free) / status->mem_total;

    /* 电源状态 */
    status->power_status = 1;

    /* 运行时间 */
    status->uptime = si.uptime;

    return XG_OK;
}

/**
 * @brief 获取设备信息
 */
int xg_biz_get_dev_info(xg_device_info_t *info)
{
    return xg_config_get_dev_info(info);
}

/**
 * @brief 设置配置
 */
int xg_biz_config_set(const char *key, const char *value)
{
    if (!key || !value) {
        return XG_ERR_INVALID_PARAM;
    }

    int ret = XG_OK;
    if (strcmp(key, "ip") == 0) {
        char ip[16], netmask[16], gateway[16];
        if (sscanf(value, "%15s %15s %15s", ip, netmask, gateway) == 3) {
            ret = xg_config_set_ip(ip, netmask, gateway);
            if (ret == XG_OK) {
                xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "IP changed to %s/%s gw %s", ip, netmask, gateway);
            }
            return ret;
        }
    } else if (strcmp(key, "netmask") == 0) {
        xg_device_config_t *cfg = xg_config_get();
        if (cfg) {
            ret = xg_config_set_ip(cfg->ip, value, cfg->gateway);
            if (ret == XG_OK) {
                xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "Netmask changed to %s", value);
            }
        }
        return ret;
    } else if (strcmp(key, "gateway") == 0) {
        xg_device_config_t *cfg = xg_config_get();
        if (cfg) {
            ret = xg_config_set_ip(cfg->ip, cfg->netmask, value);
            if (ret == XG_OK) {
                xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "Gateway changed to %s", value);
            }
        }
        return ret;
    } else if (strcmp(key, "hostname") == 0) {
        printf("[Biz] SET hostname='%s' value='%s'\n", key, value);
        int ret = xg_config_set_hostname(value);
        if (ret == XG_OK) {
            xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "Hostname changed to %s", value);
        }
        return ret;
    } else if (strcmp(key, "ssh") == 0) {
        int ret = xg_config_set_ssh(atoi(value));
        if (ret == XG_OK) {
            xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "SSH %s", atoi(value) ? "enabled" : "disabled");
        }
        return ret;
    } else if (strcmp(key, "telnet") == 0) {
        int ret = xg_config_set_telnet(atoi(value));
        if (ret == XG_OK) {
            xg_log(XG_LOG_INFO, LOG_SOURCE_CONFIG, "Telnet %s", atoi(value) ? "enabled" : "disabled");
        }
        return ret;
    } else if (strcmp(key, "log") == 0) {
        return xg_config_set_log(atoi(value));
    } else if (strcmp(key, "snmp_version") == 0) {
        return xg_config_set_snmp_version(value);
    } else if (strcmp(key, "timezone") == 0) {
        return xg_config_set_timezone(value);
    } else if (strcmp(key, "ntp") == 0) {
        return xg_config_set_ntp(value);
    }

    return XG_ERR_NOT_SUPPORTED;
}

/**
 * @brief 获取配置
 */
int xg_biz_config_get(const char *key, char *value, int len)
{
    xg_device_config_t *cfg;

    if (!key || !value || len <= 0) {
        return XG_ERR_INVALID_PARAM;
    }

    cfg = xg_config_get();
    if (!cfg) {
        return XG_ERR;
    }

    if (strcmp(key, "ip") == 0) {
        snprintf(value, len, "%s", cfg->ip);
    } else if (strcmp(key, "netmask") == 0) {
        snprintf(value, len, "%s", cfg->netmask);
    } else if (strcmp(key, "gateway") == 0) {
        snprintf(value, len, "%s", cfg->gateway);
    } else if (strcmp(key, "hostname") == 0) {
        snprintf(value, len, "%s", cfg->hostname);
    } else if (strcmp(key, "ssh") == 0) {
        snprintf(value, len, "%d", cfg->ssh_enabled);
    } else if (strcmp(key, "telnet") == 0) {
        snprintf(value, len, "%d", cfg->telnet_enabled);
    } else if (strcmp(key, "log") == 0) {
        snprintf(value, len, "%d", cfg->log_enabled);
    } else if (strcmp(key, "snmp_version") == 0) {
        snprintf(value, len, "%s", cfg->snmp_version);
    } else if (strcmp(key, "snmp_community") == 0) {
        snprintf(value, len, "%s", cfg->snmp_community);
    } else if (strcmp(key, "snmp_trap") == 0) {
        if (cfg->snmp_trap_addr[0][0]) {
            snprintf(value, len, "%s:%d", cfg->snmp_trap_addr[0], cfg->snmp_trap_port);
        }
    } else if (strcmp(key, "timezone") == 0) {
        snprintf(value, len, "%s", cfg->timezone);
    } else if (strcmp(key, "ntp") == 0) {
        snprintf(value, len, "%s", cfg->ntp_server);
    } else {
        return XG_ERR_NOT_FOUND;
    }

    return XG_OK;
}

/**
 * @brief 重启设备
 */
int xg_biz_reboot(void)
{
    xg_log(XG_LOG_WARN, LOG_SOURCE_SYSTEM, "System rebooting...");
    xg_config_save();
    printf("[Core] System will reboot in 3 seconds...\n");
    sleep(3);
    sync();
    reboot(LINUX_REBOOT_CMD_RESTART);
    return XG_OK;
}

/**
 * @brief 恢复出厂设置
 */
int xg_biz_restore(void)
{
    xg_log(XG_LOG_WARN, LOG_SOURCE_SYSTEM, "Restoring factory defaults");
    xg_config_restore();
    return xg_biz_reboot();
}

/**
 * @brief 获取日志（按页码）
 * @param log_buf 输出缓冲区
 * @param max_len 缓冲区大小
 * @param page 页码（1-based，1=最新页，每页10行）
 */
int xg_biz_get_log(char *log_buf, int max_len, int page)
{
    if (!log_buf || max_len <= 0 || page < 1) {
        return XG_ERR_INVALID_PARAM;
    }
    if (page > 120) page = 120;
    return xg_log_get(log_buf, max_len, page);
}

/**
 * @brief 触发一次 NTP 立即同步
 */
int xg_biz_ntp_sync(void)
{
    return xg_ntp_sync_once();
}

/**
 * @brief 获取 NTP 状态信息
 */
int xg_biz_ntp_get_info(xg_ntp_info_t *info)
{
    if (!info) return XG_ERR_INVALID_PARAM;
    xg_ntp_get_info(info);
    return XG_OK;
}

/**
 * @brief 设置 NTP 服务器并立即同步
 */
int xg_biz_ntp_set_server(const char *server)
{
    if (!server || !server[0]) return XG_ERR_INVALID_PARAM;
    xg_ntp_set_server(server);
    /* 同时更新配置 */
    xg_config_set_ntp(server);
    return XG_OK;
}

/**
 * @brief 设置时区
 */
int xg_biz_ntp_set_timezone(const char *tz)
{
    if (!tz || !tz[0]) return XG_ERR_INVALID_PARAM;
    int ret = xg_ntp_set_timezone(tz);
    if (ret == XG_OK) {
        xg_config_set_timezone(tz);
    }
    return ret;
}

/**
 * @brief 启用/禁用 NTP
 */
int xg_biz_ntp_enable(int enable)
{
    xg_ntp_enable(enable);
    return XG_OK;
}


/* ---- core/src/xg1x2_core.c ---- */

/**
 * @file xg1x2_core.c
 * @brief 核心服务主程序 - 光开关设备的核心进程
 */

#define _POSIX_C_SOURCE 199309L
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/select.h>
#include <pthread.h>
#include <fcntl.h>
#include <time.h>
#include <arpa/inet.h>

#include "../inc/xg1x2_core.h"
#include "../inc/xg1x2_config.h"
#include "../inc/xg1x2_common.h"
#include "../inc/xg1x2_vlan.h"
#include "../inc/xg1x2_ntp.h"
#include "../../driver/inc/xg1x2_gpio.h"
#include "../../lib/xg1x2_uds.h"
#include "../../log/inc/xg1x2_log.h"
#include "../../upgrade/inc/xg1x2_upgrade.h"
#include "../inc/xg1x2_path.h"

/* 全局状态 */
static volatile int g_running = 1;
static xg_uds_server_t *g_uds_server = NULL;
static pthread_mutex_t g_core_mutex = PTHREAD_MUTEX_INITIALIZER;
static int g_trap_fifo_fd = -1;

/* 呼吸灯线程控制 */
static pthread_t g_breathing_thread;
static volatile int g_breathing_enabled = 0;

/* 光电开关监控线程 */
static pthread_t g_switch_monitor_thread;
static volatile int g_switch_monitor_running = 0;
static xg_switch_state_t g_last_switch_state = {
    .port = XG_SWITCH_PORT_UNKNOWN,
    .status = XG_SWITCH_OK,
    .pd0_val = -1,
    .pd1_val = -1,
    .pd21_val = -1,
    .pd22_val = -1,
    .pd20_val = 0,
    .last_switch_time = 0,
    .switch_count = 0,
};

/* 信号处理 */
static void signal_handler(int signo)
{
    printf("\n[Core] Received signal %d, shutting down...\n", signo);
    g_running = 0;
}

/**
 * @brief 初始化信号处理
 */
void xg_core_signal_init(void)
{
    struct sigaction sa;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    sigaction(SIGINT,  &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGSEGV, &sa, NULL);
}

/**
 * @brief 呼吸灯线程
 * 使用正弦函数模拟呼吸灯效果，周期2秒
 */
static void* breathing_thread(void *arg)
{
    (void)arg;
    struct timespec ts;
    float phase = 0.0f;
    const float freq = 0.5f; /* 0.5Hz, 周期2秒 */
    const int duty_cycle = 500; /* 半周期500ms */

    printf("[Core] Breathing LED thread started\n");

    while (g_running && g_breathing_enabled) {
#if XG_ARCH_ARM
        /* ARM真实硬件：使用PWM或GPIO翻转模拟呼吸灯 */
        static int led_on = 0;
        /* 简化实现：在占空比窗口内亮灯 */
        /* 精确实现需要timerfd，此处做近似模拟 */
        clock_gettime(CLOCK_MONOTONIC, &ts);
        float t = ts.tv_sec + ts.tv_nsec / 1e9f;
        float sine = (sinf(2 * 3.14159f * freq * t) + 1.0f) / 2.0f; /* 0~1 */
        int on = (sine > 0.5f) ? 1 : 0;

        if (on != led_on) {
            led_on = on;
            xg_gpio_power_led_set(led_on ? XG_GPIO_LED_ON : XG_GPIO_LED_OFF);
        }
#endif
#if XG_ARCH_X86
        /* 无操作 */
#endif
        usleep(50000); /* 50ms采样间隔 */
    }

    printf("[Core] Breathing LED thread stopped\n");
    return NULL;
}

/**
 * @brief 启动呼吸灯线程
 */
static int start_breathing_led(void)
{
    if (g_breathing_enabled) {
        return XG_OK;
    }

    g_breathing_enabled = 1;

    int ret = pthread_create(&g_breathing_thread, NULL, breathing_thread, NULL);
    if (ret != 0) {
        printf("[Core] Failed to create breathing thread: %s\n", strerror(ret));
        g_breathing_enabled = 0;
        return XG_ERR;
    }

    pthread_detach(g_breathing_thread);
    return XG_OK;
}

/**
 * @brief 停止呼吸灯线程
 */
static void stop_breathing_led(void)
{
    g_breathing_enabled = 0;
}

/* 前向声明：Trap FIFO 通知（定义在后面）*/
static void trap_fifo_notify(const char *fmt, ...);

/* ============================================
 * 光电开关监控线程
 * 每 500ms 读取一次输入引脚状态，
 * 检测光路切换和异常，并更新 LED
 * ============================================ */
static void* switch_monitor_thread(void *arg)
{
    (void)arg;
    xg_switch_state_t cur;
    time_t last_log_time = 0;

    printf("[Core] Switch monitor thread started\n");

    while (g_running && g_switch_monitor_running) {

#if XG_ARCH_ARM
        /* 读取当前光路状态（同时更新 PD21/PD22 LED）*/
        if (xg_gpio_switch_read(&cur) != XG_OK) {
            usleep(500000);
            continue;
        }
#elif XG_ARCH_X86
        if (xg_gpio_switch_read(&cur) != XG_OK) {
            usleep(500000);
            continue;
        }
#endif

        /* 判断是否有变化 */
        int changed = 0;
        int became_normal = 0;
        int became_err = 0;
        int switch_changed = 0;

        if (g_last_switch_state.pd0_val != cur.pd0_val ||
            g_last_switch_state.pd1_val != cur.pd1_val) {
            changed = 1;
            if (g_last_switch_state.status == XG_SWITCH_ERR && cur.status == XG_SWITCH_OK) {
                became_normal = 1;
            }
            if (g_last_switch_state.status == XG_SWITCH_OK && cur.status == XG_SWITCH_ERR) {
                became_err = 1;
            }
            if (g_last_switch_state.port != cur.port && cur.status == XG_SWITCH_OK) {
                switch_changed = 1;
            }
        }

        if (changed) {
            /* 写日志（限速：每秒最多一次）*/
            time_t now = time(NULL);
            if (now - last_log_time >= 1) {
                last_log_time = now;

                if (became_err) {
                    xg_log(XG_LOG_WARN, LOG_SOURCE_SWITCH,
                            "Optical switch ERROR: PD0=%d PD1=%d (both high or both low)",
                            cur.pd0_val, cur.pd1_val);
                    /* 发送 Trap */
                    trap_fifo_notify("switch:error");
                } else if (became_normal) {
                    xg_log(XG_LOG_INFO, LOG_SOURCE_SWITCH,
                            "Optical switch recovered to port %d",
                            (int)cur.port);
                    trap_fifo_notify("switch:normal");
                } else if (switch_changed) {
                    xg_log(XG_LOG_INFO, LOG_SOURCE_SWITCH,
                            "Optical switch detected: port %d", (int)cur.port);
                    trap_fifo_notify("switch:%d", (int)cur.port);
                }
            }
        }

        g_last_switch_state = cur;
        usleep(500000); /* 500ms 轮询 */
    }

    printf("[Core] Switch monitor thread stopped\n");
    return NULL;
}

/**
 * @brief 启动光电开关监控线程
 */
static int start_switch_monitor(void)
{
    if (g_switch_monitor_running) return XG_OK;

    g_switch_monitor_running = 1;
    int ret = pthread_create(&g_switch_monitor_thread, NULL,
                             switch_monitor_thread, NULL);
    if (ret != 0) {
        printf("[Core] Failed to create switch monitor thread: %s\n",
               strerror(ret));
        g_switch_monitor_running = 0;
        return XG_ERR;
    }
    pthread_detach(g_switch_monitor_thread);
    return XG_OK;
}

/**
 * @brief 停止光电开关监控线程
 */
static void stop_switch_monitor(void)
{
    g_switch_monitor_running = 0;
}

/**
 * @brief 向 Trap FIFO 写入事件（通知 Python Bridge 发送 Trap）
 * @param fmt 事件格式，如 "switch:%d"
 * @param ... 参数
 */
static void trap_fifo_notify(const char *fmt, ...)
{
    if (g_trap_fifo_fd < 0) {
        /* 尝试重新打开 FIFO */
        g_trap_fifo_fd = open(XG_SWITCH_FIFO, O_WRONLY | O_NONBLOCK);
        if (g_trap_fifo_fd < 0) {
            return;
        }
    }

    char msg[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(msg, sizeof(msg), fmt, args);
    va_end(args);

    ssize_t written = write(g_trap_fifo_fd, msg, strlen(msg));
    (void)written;
    printf("[Core] Trap event: %s\n", msg);
}

/* ============================================
 * 命令处理（核心业务逻辑）
 * ============================================ */

/**
 * @brief 处理客户端命令
 * @param cmd 命令ID（uint16_t）
 */
int xg_core_handle_cmd(uint16_t cmd, const void *in_data, uint32_t in_len,
                       void *out_data, uint32_t *out_len)
{
    int ret = XG_OK;
    char tmp[256] = {0};

    switch (cmd) {
        case XG_CMD_SWITCH_SET: {
            /* 光路切换: data = 4字节 int (网络序/big-endian) */
            int port;
            if (in_len == 0) {
                port = 1;
            } else if (in_len == 1) {
                port = (int)((const uint8_t*)in_data)[0];
            } else {
                /* 按4字节 int 解析（网络序） */
                uint32_t v = ((uint32_t)((const uint8_t*)in_data)[0] << 24) |
                             ((uint32_t)((const uint8_t*)in_data)[1] << 16) |
                             ((uint32_t)((const uint8_t*)in_data)[2] << 8) |
                             ((uint32_t)((const uint8_t*)in_data)[3]);
                port = (int)ntohl(v);
            }

            if (port < 1 || port > 2) {
                ret = XG_ERR_INVALID_PARAM;
                break;
            }

            ret = xg_biz_switch_set(port);
            if (ret == XG_OK) {
                snprintf(tmp, sizeof(tmp), "Switched to port %d", port);
                /* 通知 Trap 发送者（Python Bridge）光路已切换 */
                trap_fifo_notify("switch:%d", port);
            } else {
                snprintf(tmp, sizeof(tmp), "Switch failed: %d", ret);
            }
            break;
        }

        case XG_CMD_SWITCH_GET: {
            /* 获取当前光路 - 返回4字节 int (网络序/big-endian) */
            int port = xg_biz_switch_get();
            printf("[Core] SWITCH_GET: port=%d\n", port);
            if (out_data && out_len && *out_len >= sizeof(int)) {
                uint32_t v = htonl((uint32_t)port);
                ((uint8_t*)out_data)[0] = (uint8_t)((v >> 24) & 0xFF);
                ((uint8_t*)out_data)[1] = (uint8_t)((v >> 16) & 0xFF);
                ((uint8_t*)out_data)[2] = (uint8_t)((v >> 8) & 0xFF);
                ((uint8_t*)out_data)[3] = (uint8_t)(v & 0xFF);
                *out_len = sizeof(int);
                return XG_OK;
            }
            snprintf(tmp, sizeof(tmp), "Current port: %d", port);
            break;
        }

        case XG_CMD_SWITCH_STATUS: {
            /* 获取完整光电开关状态（包含PD输入/LED输出/异常状态）*/
            xg_switch_state_t st;
            memset(&st, 0, sizeof(st));
#if XG_ARCH_ARM
            int r = xg_gpio_switch_read(&st);
#else
            int r = xg_gpio_switch_read(&st);
#endif
            if (r == XG_OK && out_data && out_len) {
                int copylen = (int)sizeof(st) < *out_len ? (int)sizeof(st) : *out_len;
                memcpy(out_data, &st, copylen);
                *out_len = copylen;
                return XG_OK;
            }
            break;
        }

        case XG_CMD_VLAN_GET: {
            char buf[sizeof(xg_vlan_config_t)];
            int r = xg_biz_vlan_get(buf, sizeof(buf));
            if (r == XG_OK && out_data && out_len && *out_len >= sizeof(xg_vlan_config_t)) {
                memcpy(out_data, buf, sizeof(xg_vlan_config_t));
                *out_len = sizeof(xg_vlan_config_t);
                return XG_OK;
            }
            snprintf(tmp, sizeof(tmp), "VLAN get failed");
            break;
        }

        case XG_CMD_VLAN_SET: {
            ret = xg_biz_vlan_set(in_data, (int)in_len);
            snprintf(tmp, sizeof(tmp), ret == XG_OK ? "VLAN updated" : "VLAN update failed");
            break;
        }

        case XG_CMD_DEV_INFO: {
            xg_device_info_t info;
            xg_biz_get_dev_info(&info);
            if (out_data && out_len && *out_len >= sizeof(info)) {
                memcpy(out_data, &info, sizeof(info));
                *out_len = sizeof(info);
                return XG_OK;
            }
            snprintf(tmp, sizeof(tmp), "Model: %s, SW: %s", info.model, info.sw_version);
            break;
        }

        case XG_CMD_SYS_STATUS: {
            xg_sys_status_t status;
            xg_biz_get_sys_status(&status);
            if (out_data && out_len && *out_len >= sizeof(status)) {
                memcpy(out_data, &status, sizeof(status));
                *out_len = sizeof(status);
                return XG_OK;
            }
            snprintf(tmp, sizeof(tmp), "CPU: %.1f%%, Mem: %.1f%%",
                    status.cpu_usage, status.mem_usage);
            break;
        }

        case XG_CMD_CONFIG_GET: {
            if (in_data && in_len > 0) {
                char key[64] = {0};
                char value[128] = {0};
                int klen = in_len < 63 ? in_len : 63;
                memcpy(key, in_data, klen);
                ret = xg_biz_config_get(key, value, sizeof(value));
                if (ret == XG_OK && out_data && out_len) {
                    strncpy(out_data, value, *out_len - 1);
                    ((char*)out_data)[*out_len - 1] = '\0';
                    *out_len = strlen(out_data) + 1;
                    return XG_OK;
                }
            }
            ret = XG_ERR_NOT_FOUND;
            break;
        }

        case XG_CMD_CONFIG_SET: {
            if (in_data && in_len > 0) {
                const char *p = in_data;
                char key[64] = {0}, value[128] = {0};
                int i = 0;
                while (i < in_len && p[i] != '\0' && i < 63) {
                    key[i] = p[i];
                    i++;
                }
                if (i < (int)in_len) {
                    int j = 0;
                    while (i + j + 1 < (int)in_len && j < 127) {
                        value[j] = p[i + j + 1];
                        j++;
                    }
                }
                ret = xg_biz_config_set(key, value);
                if (ret == XG_OK) {
                    snprintf(tmp, sizeof(tmp), "Configuration updated");
                }
            } else {
                ret = XG_ERR_INVALID_PARAM;
            }
            break;
        }

        case XG_CMD_CONFIG_SAVE: {
            ret = xg_config_save();
            snprintf(tmp, sizeof(tmp), ret == XG_OK ? "Config saved" : "Save failed");
            break;
        }

        case XG_CMD_CONFIG_RESET: {
            xg_log(XG_LOG_WARN, LOG_SOURCE_CONFIG, "Factory reset initiated");
            ret = xg_biz_restore();
            snprintf(tmp, sizeof(tmp), "Factory reset");
            break;
        }

        case XG_CMD_SYS_REBOOT: {
            ret = xg_biz_reboot();
            snprintf(tmp, sizeof(tmp), "Rebooting...");
            break;
        }

        case XG_CMD_LOG_GET: {
            int page = 1;
            if (in_len >= 4) {
                page = ((int)((const uint8_t*)in_data)[0] << 24) |
                       ((int)((const uint8_t*)in_data)[1] << 16) |
                       ((int)((const uint8_t*)in_data)[2] << 8) |
                       ((int)((const uint8_t*)in_data)[3]);
            }
            if (page < 1) page = 1;
            if (page > 120) page = 120;

            printf("[Core] LOG_GET: page=%d\n", page);
            ret = xg_biz_get_log(out_data, out_len ? *out_len : 8192, page);
            if (ret == XG_OK && out_len) {
                *out_len = strlen(out_data) + 1;
                return XG_OK;
            }
            snprintf(tmp, sizeof(tmp), "No logs available");
            break;
        }

        case XG_CMD_PASSWORD_CHECK: {
            /* 密码验证请求: data=明文密码字符串 */
            if (in_data && in_len > 0) {
                char input_pwd[64] = {0};
                int plen = in_len < sizeof(input_pwd) - 1 ? in_len : sizeof(input_pwd) - 1;
                memcpy(input_pwd, in_data, plen);
                input_pwd[plen] = '\0';

                ret = xg_config_check_password(input_pwd);
                if (ret == XG_OK) {
                    snprintf(tmp, sizeof(tmp), "Password OK");
                } else {
                    snprintf(tmp, sizeof(tmp), "Password failed");
                }
            } else {
                ret = XG_ERR_INVALID_PARAM;
            }
            break;
        }

        /* ---- 用户管理命令 ---- */
        case XG_CMD_USER_LOGIN: {
            /* data = "username\0password\0" */
            char username[64] = {0};
            char password[64] = {0};
            if (in_data && in_len > 0) {
                int pos = 0;
                int i = 0;
                while (pos < (int)in_len && i < 63 && ((const char*)in_data)[pos] != '\0') {
                    username[i++] = ((const char*)in_data)[pos++];
                }
                username[i] = '\0';
                pos++; i = 0;
                while (pos < (int)in_len && i < 63 && ((const char*)in_data)[pos] != '\0') {
                    password[i++] = ((const char*)in_data)[pos++];
                }
                password[i] = '\0';
            }
            int priv = xg_config_check_user(username, password);
            if (priv >= 0) {
                snprintf(tmp, sizeof(tmp), "LOGIN_OK:%d:%s", priv, username);
                printf("[Core] USER_LOGIN: user=%s priv=%d OK\n", username, priv);
            } else {
                snprintf(tmp, sizeof(tmp), "LOGIN_FAILED");
                printf("[Core] USER_LOGIN: user=%s FAILED\n", username);
            }
            ret = (priv >= 0) ? XG_OK : XG_ERR_AUTH_FAILED;
            break;
        }

        case XG_CMD_USER_ADD: {
            /* data = "username\0password\0privilege(1byte)\0" */
            char username[64] = {0};
            char password[64] = {0};
            int privilege = 5;
            if (in_data && in_len > 0) {
                int pos = 0;
                int i = 0;
                while (pos < (int)in_len && i < 63 && ((const char*)in_data)[pos] != '\0') {
                    username[i++] = ((const char*)in_data)[pos++];
                }
                username[i] = '\0';
                pos++; i = 0;
                while (pos < (int)in_len && i < 63 && ((const char*)in_data)[pos] != '\0') {
                    password[i++] = ((const char*)in_data)[pos++];
                }
                password[i] = '\0';
                pos++; i = 0;
                if (pos < (int)in_len) {
                    privilege = ((const uint8_t*)in_data)[pos];
                }
            }
            printf("[Core] USER_ADD: user=%s priv=%d\n", username, privilege);
            int r = xg_config_add_user(username, password, privilege);
            snprintf(tmp, sizeof(tmp), r == 0 ? "User added" : "Failed");
            ret = r;
            break;
        }

        case XG_CMD_USER_DEL: {
            /* data = "username\0" */
            char username[64] = {0};
            if (in_data && in_len > 0) {
                int i = 0;
                while (i < 63 && i < (int)in_len && ((const char*)in_data)[i] != '\0') {
                    username[i] = ((const char*)in_data)[i];
                    i++;
                }
                username[i] = '\0';
            }
            printf("[Core] USER_DEL: user=%s\n", username);
            int r = xg_config_del_user(username);
            snprintf(tmp, sizeof(tmp), r == 0 ? "User deleted" : "User not found");
            ret = r;
            break;
        }

        case XG_CMD_USER_LIST: {
            xg_user_t users[XG_MAX_USERS];
            int n = xg_config_list_users(users, XG_MAX_USERS);
            if (out_data && out_len && *out_len >= n * sizeof(xg_user_t)) {
                memcpy(out_data, users, n * sizeof(xg_user_t));
                *out_len = n * sizeof(xg_user_t);
                return XG_OK;
            }
            snprintf(tmp, sizeof(tmp), "User list unavailable");
            ret = XG_ERR;
            break;
        }

        case XG_CMD_NTP_SYNC: {

        case XG_CMD_USER_RESET: {
            if (!in_data || in_len == 0) {
                snprintf(tmp, sizeof(tmp), "Usage: reset user <username>");
                ret = XG_ERR_INVALID_PARAM;
                break;
            }
            char uname[64] = {0};
            int ul = in_len < (int)sizeof(uname) ? in_len : (int)sizeof(uname) - 1;
            memcpy(uname, in_data, ul);
            if (xg_config_reset_user(uname) == 0) {
                snprintf(tmp, sizeof(tmp), "User %s password reset to username", uname);
                ret = XG_OK;
            } else {
                snprintf(tmp, sizeof(tmp), "User %s not found", uname);
                ret = XG_ERR_NOT_FOUND;
            }
            break;
        }
            ret = xg_biz_ntp_sync();
            snprintf(tmp, sizeof(tmp), ret == XG_OK ? "NTP sync triggered" : "NTP sync failed");
            break;
        }

        case XG_CMD_NTP_GET_INFO: {
            xg_ntp_info_t info;
            xg_biz_ntp_get_info(&info);
            if (out_data && out_len && *out_len >= sizeof(info)) {
                memcpy(out_data, &info, sizeof(info));
                *out_len = sizeof(info);
                return XG_OK;
            }
            snprintf(tmp, sizeof(tmp), "NTP info unavailable");
            break;
        }

        /* ---- 升级命令 ---- */
        case XG_CMD_FW_TRANSFER: {
            /* data = "url\0localname\0"
             * 下载耗时长，用异步接口立即返回 */
            static char s_url[256] = {0};
            static char s_localname[64] = {0};
            memset(s_url, 0, sizeof(s_url));
            memset(s_localname, 0, sizeof(s_localname));

            if (in_data && in_len > 0) {
                const char *p = in_data;
                int urllen = 0;
                while (urllen < (int)in_len && urllen < 255 && p[urllen] != '\0') {
                    s_url[urllen] = p[urllen];
                    urllen++;
                }
                s_url[urllen] = '\0';
                int localoff = urllen + 1;
                if (localoff < (int)in_len) {
                    int i = 0;
                    while (localoff + i < (int)in_len && i < 63 && p[localoff + i] != '\0') {
                        s_localname[i] = p[localoff + i];
                        i++;
                    }
                    s_localname[i] = '\0';
                }
            }

            printf("[Core] FW_TRANSFER: url=%s local=%s\n",
                   s_url, s_localname);

            xg1x2_upgrade_download_async(s_url[0] ? s_url : NULL,
                                          s_localname[0] ? s_localname : NULL);
            snprintf(tmp, sizeof(tmp), "Download started");
            ret = XG_OK;
            break;
        }

        case XG_CMD_FW_VERIFY: {
            /* data = "filepath\0hash_type(1B)\0expected_hash\0" */
            char path[256] = {0};
            xg_upg_hash_type_t ht = XG_UPG_HASH_NONE;
            char expected[128] = {0};
            if (in_data && in_len > 0) {
                int pos = 0;
                /* 读取 path（null-terminated） */
                int i = 0;
                while (pos < (int)in_len && i < 255 && ((const char*)in_data)[pos] != '\0') {
                    path[i++] = ((const char*)in_data)[pos++];
                }
                path[i] = '\0';
                pos++; /* 跳过 path 末尾的 null */
                /* 读取 hash_type（1 byte） */
                if (pos < (int)in_len) {
                    ht = (xg_upg_hash_type_t)((const uint8_t*)in_data)[pos];
                    pos++; /* 跳过 hash_type 字节 */
                }
                /* 读取 expected hash（null-terminated） */
                i = 0;
                while (pos < (int)in_len && i < 127 && ((const char*)in_data)[pos] != '\0') {
                    expected[i++] = ((const char*)in_data)[pos++];
                }
                expected[i] = '\0';
            }
            printf("[Core] FW_VERIFY: path=%s type=%d expected=%s\n", path, ht, expected);
            ret = xg1x2_upgrade_verify(
                path[0] ? path : NULL,
                ht,
                expected[0] ? expected : NULL);
            snprintf(tmp, sizeof(tmp), "%s",
                     ret == XG_UPG_OK ? "Verify OK" : "Verify failed");
            break;
        }

        case XG_CMD_FW_APPLY: {
            /* data = "filepath\0" */
            char path[256] = {0};
            if (in_data && in_len > 0) {
                int i = 0;
                while (i < 255 && i < (int)in_len && ((const char*)in_data)[i] != '\0') {
                    path[i] = ((const char*)in_data)[i];
                    i++;
                }
                path[i] = '\0';
            }
            printf("[Core] FW_APPLY: path=%s\n", path);
            ret = xg1x2_upgrade_apply(path[0] ? path : NULL);
            snprintf(tmp, sizeof(tmp), "%s",
                     ret == XG_UPG_OK ? "Apply OK" : "Apply failed");
            break;
        }

        case XG_CMD_FW_STATUS: {
            xg_upgrade_status_t st;
            ret = xg1x2_upgrade_status(&st);
            if (ret == XG_UPG_OK && out_data && out_len && *out_len >= sizeof(st)) {
                memcpy(out_data, &st, sizeof(st));
                *out_len = sizeof(st);
                return XG_OK;
            }
            snprintf(tmp, sizeof(tmp), "Upgrade status unavailable");
            break;
        }

        default:
            ret = XG_ERR_NOT_SUPPORTED;
            snprintf(tmp, sizeof(tmp), "Unknown command: %d", cmd);
            break;
    }

    /* 通用返回处理 */
    if (out_data && out_len) {
        if (ret == XG_OK && tmp[0]) {
            strncpy(out_data, tmp, *out_len - 1);
            ((char*)out_data)[*out_len - 1] = '\0';
            *out_len = strlen(out_data) + 1;
        } else if (ret != XG_OK) {
            snprintf(out_data, *out_len, "Error: %s", xg_strerror(ret));
            *out_len = strlen(out_data) + 1;
        }
    }

    return ret;
}

/* ============================================
 * 客户端连接处理
 * ============================================ */

static void* client_handler(void *arg)
{
    int client_fd = *(int*)arg;
    free(arg);

    printf("[Core] Client connected: fd=%d\n", client_fd);

    uint8_t type;
    uint16_t cmd;
    uint8_t recv_buf[4096];
    uint8_t send_buf[4096];
    uint32_t recv_len, send_len;
    int ret;

    while (g_running) {
        recv_len = sizeof(recv_buf);
        ret = xg_uds_recv(client_fd, &type, &cmd, recv_buf, &recv_len, 5000);

        if (ret == XG_ERR_TIMEOUT) {
            continue;
        } else if (ret != XG_OK) {
            printf("[Core] Client disconnected: fd=%d\n", client_fd);
            break;
        }

        printf("[Core] Received cmd=%d, type=%d, len=%d\n", cmd, type, recv_len);

        send_len = sizeof(send_buf);
        ret = xg_core_handle_cmd(cmd, recv_buf, recv_len, send_buf, &send_len);

        uint8_t rsp_type = (ret == XG_OK) ? XG_MSG_TYPE_RSP : XG_MSG_TYPE_RSP;
        xg_uds_send(client_fd, rsp_type, cmd, send_buf, send_len);
    }

    close(client_fd);
    return NULL;
}

/**
 * @brief 主循环
 */
static int core_main_loop(void)
{
    int ret;
    int maxfd;
    fd_set rfds;
    struct timeval tv;

    printf("[Core] Entering main loop...\n");

    while (g_running) {
        FD_ZERO(&rfds);
        FD_SET(g_uds_server->sockfd, &rfds);
        maxfd = g_uds_server->sockfd;

        tv.tv_sec = 1;
        tv.tv_usec = 0;

        ret = select(maxfd + 1, &rfds, NULL, NULL, &tv);

        if (ret < 0) {
            if (errno == EINTR) {
                continue;
            }
            printf("[Core] Select error: %s\n", strerror(errno));
            break;
        }

        if (ret == 0) {
            continue;
        }

        if (FD_ISSET(g_uds_server->sockfd, &rfds)) {
            int *client_fd = malloc(sizeof(int));
            if (!client_fd) {
                continue;
            }
            *client_fd = xg_uds_server_accept(g_uds_server);

            if (*client_fd >= 0) {
                pthread_t tid;
                if (pthread_create(&tid, NULL, client_handler, client_fd) != 0) {
                    free(client_fd);
                    close(*client_fd);
                } else {
                    pthread_detach(tid);
                }
            } else {
                free(client_fd);
            }
        }
    }

    return XG_OK;
}

/* ============================================
 * 主函数
 * ============================================ */

int main(int argc, char *argv[])
{
    int ret;

    printf("======================================\n");
    printf("  XG1X2 Optical Switch Core Service\n");
    printf("  Version: %s\n", XG1X2_VERSION_STR);
#if XG_ARCH_X86
    printf("  Mode: SIMULATION (x86)\n");
#else
    printf("  Mode: HARDWARE (ARM)\n");
#endif
    printf("======================================\n\n");

    xg_core_signal_init();

    /* 初始化GPIO（ARM真实，x86模拟） */
    printf("[Core] Initializing GPIO...\n");
    ret = xg_gpio_init();
    if (ret != XG_OK) {
        fprintf(stderr, "[Core] GPIO init failed: %d\n", ret);
    }

    /* 初始化日志系统 */
    printf("[Core] Initializing logging...\n");
    ret = xg_log_init();
    if (ret != XG_OK) {
        fprintf(stderr, "[Core] Log init failed: %d\n", ret);
    }
    xg_log(XG_LOG_INFO, LOG_SOURCE_CORE, "Core service started (v%s)", XG1X2_VERSION_STR);

    /* 初始化配置 */
    printf("[Core] Loading configuration...\n");
    ret = xg_config_load();
    if (ret != XG_OK) {
        fprintf(stderr, "[Core] Config load failed: %d\n", ret);
    }

    /* 初始化升级模块 */
    printf("[Core] Initializing upgrade module...\n");
    ret = xg1x2_upgrade_init();
    if (ret != XG_UPG_OK) {
        fprintf(stderr, "[Core] Upgrade init failed: %d\n", ret);
    }

    /* 初始化 VLAN 模块 */
    printf("[Core] Initializing VLAN module...\n");
    xg_vlan_init();

    /* 初始化 NTP 同步模块（从配置读取服务器和时区） */
    {
        xg_device_config_t *cfg = xg_config_get();
        printf("[Core] Initializing NTP module (server=%s, tz=%s)...\n",
               cfg->ntp_server, cfg->timezone);
        xg_ntp_init(cfg->ntp_server, cfg->timezone);
    }

    /* 打开 Trap FIFO（光路切换事件通知） */
    mkdir(XG_RUN_DIR, 0755);
    unlink(XG_SWITCH_FIFO);  /* 确保不存在 */
    if (mkfifo(XG_SWITCH_FIFO, 0666) == 0) {
        printf("[Core] Created trap FIFO: %s\n", XG_SWITCH_FIFO);
    }
    g_trap_fifo_fd = open(XG_SWITCH_FIFO, O_WRONLY | O_NONBLOCK);
    if (g_trap_fifo_fd >= 0) {
        printf("[Core] Trap FIFO opened (write): %s\n", XG_SWITCH_FIFO);
    } else {
        int err = errno;  /* 捕获 errno（后续调用可能覆盖） */
        printf("[Core] Trap FIFO deferred (no reader yet, errno=%d: %s): %s\n",
               err, strerror(err), XG_SWITCH_FIFO);
        g_trap_fifo_fd = -1;
    }

    /* ARM：点亮系统运行灯；x86：模拟模式 */
#if XG_ARCH_ARM
    xg_gpio_power_led_set(XG_GPIO_LED_ON);
    /* 初始读取一次光路状态（同时更新PD21/PD22 LED）*/
    {
        xg_switch_state_t st;
        if (xg_gpio_switch_read(&st) == XG_OK) {
            printf("[Core] Initial switch: port=%d, PD0=%d, PD1=%d, status=%s\n",
                   (int)st.port, st.pd0_val, st.pd1_val,
                   st.status == XG_SWITCH_OK ? "OK" : "ERROR");
        }
    }
#endif

    /* 启动呼吸灯线程（仅PD20闪烁）*/
    start_breathing_led();
    /* 启动光电开关监控线程（读PD0/PD1 + 更新LED）*/
    start_switch_monitor();

    /* 创建UDS服务器 */
    printf("[Core] Creating UDS server: %s\n", XG1X2_CORE_SOCK);
    g_uds_server = xg_uds_server_create(XG1X2_CORE_SOCK);
    if (!g_uds_server) {
        fprintf(stderr, "[Core] UDS server create failed\n");
        return 1;
    }

    ret = xg_uds_server_start(g_uds_server, 10);
    if (ret != XG_OK) {
        fprintf(stderr, "[Core] UDS server start failed: %d\n", ret);
        return 1;
    }

    printf("[Core] Core service started successfully!\n");
    printf("[Core] Waiting for connections...\n\n");

    core_main_loop();

    /* 清理 */
    printf("[Core] Shutting down...\n");
    stop_switch_monitor();
    stop_breathing_led();
    xg_ntp_stop();

    if (g_trap_fifo_fd >= 0) {
        close(g_trap_fifo_fd);
        g_trap_fifo_fd = -1;
    }

    xg_gpio_deinit();

    xg_config_save();
    xg_log_stop();
    xg_uds_server_destroy(g_uds_server);

    printf("[Core] Exit.\n");
    return 0;
}


/* ---- cli/common/src/xg1x2_cli.c ---- */

/**
 * @file xg1x2_cli.c
 * @brief CLI通用库实现 - 思科风格CLI命令解析
 *
 * 字节序约定：所有多字节字段使用网络序（大端序）传输。
 *   - 发送: htonl()
 *   - 接收: ntohl()
 * 这确保 C/Python 跨语言通信正确。
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <stdarg.h>
#include <errno.h>
#include <sys/un.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <termios.h>
#include <time.h>
#include <arpa/inet.h>

#include "xg1x2_cli.h"
#include "../../core/inc/xg1x2_common.h"
#include "../../core/inc/xg1x2_config.h"
#include "../../upgrade/inc/xg1x2_upgrade.h"
#include "../../driver/inc/xg1x2_gpio.h"

/* 核心服务socket路径 - 与 xg1x2_path.h 保持一致 */
#define CORE_SOCK_PATH  XG1X2_CORE_SOCK

/* 默认特权密码（未设置时）*/
#define DEFAULT_PRIV_PASSWORD "admin"

/* UDS 协议常量 - 来自 xg1x2_common.h */
#define CLI_UDS_MAGIC   XG_UDS_MAGIC
#define CLI_UDS_VERSION XG_UDS_VERSION

/* ============================================
 * 内部：UDS通信
 * ============================================ */

static int uds_connect(int sockfd, const char *path)
{
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, path, sizeof(addr.sun_path) - 1);
    return (connect(sockfd, (struct sockaddr*)&addr, sizeof(addr)) == 0) ? XG_OK : XG_ERR;
}

static int uds_send(int sockfd, uint16_t cmd, const void *data, int len)
{
    /* 构建协议头 - 所有多字节字段使用网络序（大端序） */
    uint8_t hdr[21];
    /* magic: 4字节网络序 */
    uint32_t magic = htonl(CLI_UDS_MAGIC);
    memcpy(&hdr[0], &magic, 4);
    /* version: 2字节网络序 */
    uint16_t ver = htons(CLI_UDS_VERSION);
    memcpy(&hdr[4], &ver, 2);
    /* type, cmd, length, seq, reserved */
    hdr[6] = XG_MSG_TYPE_CMD;
    uint16_t c = htons(cmd);
    memcpy(&hdr[7], &c, 2);
    uint32_t l = htonl(len);
    memcpy(&hdr[9], &l, 4);
    uint32_t s = htonl(0);
    memcpy(&hdr[13], &s, 4);
    uint32_t r = htonl(0);
    memcpy(&hdr[17], &r, 4);

    ssize_t sent = 0;
    while (sent < 21) {
        ssize_t n = send(sockfd, hdr + sent, 21 - sent, MSG_NOSIGNAL);
        if (n <= 0) return XG_ERR;
        sent += n;
    }

    if (data && len > 0) {
        sent = 0;
        const uint8_t *buf = (const uint8_t*)data;
        while (sent < len) {
            ssize_t n = send(sockfd, buf + sent, len - sent, MSG_NOSIGNAL);
            if (n <= 0) return XG_ERR;
            sent += n;
        }
    }
    return XG_OK;
}

static int uds_recv(int sockfd, void *data, int *len, int timeout_ms)
{
    if (timeout_ms > 0) {
        fd_set rfds;
        struct timeval tv;
        FD_ZERO(&rfds);
        FD_SET(sockfd, &rfds);
        tv.tv_sec = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;
        if (select(sockfd + 1, &rfds, NULL, NULL, &tv) <= 0) {
            return XG_ERR_TIMEOUT;
        }
    }

    /* 循环接收完整的21字节header（避免TCP分片导致部分读取） */
    uint8_t hdr[21];
    ssize_t r = 0, total = 0;
    while (total < 21) {
        r = recv(sockfd, hdr + total, 21 - total, 0);
        if (r <= 0) return XG_ERR;  /* 连接关闭或错误 */
        total += r;
    }

    /* 解析 header - magic/cmd/length 使用网络序，需转换 */
    uint32_t magic, length_net;
    memcpy(&magic, &hdr[0], 4);
    if (ntohl(magic) != CLI_UDS_MAGIC) {
        return XG_ERR;  /* 协议错误 */
    }
    memcpy(&length_net, &hdr[9], 4);
    uint32_t data_len = ntohl(length_net);

    if (data && data_len > 0) {
        if ((int)data_len > *len) return XG_ERR_NO_MEMORY;
        total = 0;
        uint8_t *buf = (uint8_t*)data;
        while ((ssize_t)data_len > total) {
            r = recv(sockfd, buf + total, data_len - total, 0);
            if (r <= 0) return XG_ERR;
            total += r;
        }
    }
    *len = data_len;
    return XG_OK;
}

/* 全局UDS客户端 */
static int g_uds_sockfd = -1;
static char g_uds_path[256] = CORE_SOCK_PATH;

static int ensure_uds_connection(void)
{
    if (g_uds_sockfd >= 0) {
        /* 简单检测：尝试发送0字节，如果连接已断开会返回错误 */
        int ret = send(g_uds_sockfd, "", 0, MSG_NOSIGNAL);
        if (ret >= 0) return XG_OK;
        /* 连接断开，关闭重建 */
        close(g_uds_sockfd);
        g_uds_sockfd = -1;
    }

    g_uds_sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (g_uds_sockfd < 0) return XG_ERR;

    int ret = uds_connect(g_uds_sockfd, g_uds_path);
    if (ret != XG_OK) {
        close(g_uds_sockfd);
        g_uds_sockfd = -1;
        return ret;
    }
    return XG_OK;
}

/*------------------------------------------------------------------------------
 * UDS通信封装 - 适配本地static实现
 *
 * 本地 uds_send 签名 (4参数):
 *   int uds_send(int sockfd, uint16_t cmd, const void *data, int len)
 *   注意：uds_send 内部将 type=XG_MSG_TYPE_CMD 写入header
 *
 * 本地 uds_recv 签名 (4参数):
 *   int uds_recv(int sockfd, void *data, int *len, int timeout_ms)
 *   注意：uds_recv 解析header，但不在返回值中暴露 type/cmd
 *
 * recv_buf_len 用 int（与 uds_recv 的 int* 匹配）
 *------------------------------------------------------------------------------*/
static int call_core(uint16_t cmd, const void *send_data, int send_len,
                     void *recv_data, int recv_buf_len)
{
    int ret;
    int rlen = recv_buf_len;  /* 传递给 uds_recv 的 int* */

    /* 每次通信都使用独立socket，避免TCP粘包问题 */
    if (g_uds_sockfd >= 0) {
        close(g_uds_sockfd);
        g_uds_sockfd = -1;
    }

    ret = ensure_uds_connection();
    if (ret != XG_OK) return ret;

    /* uds_send: (sockfd, cmd, data, len) - type 在 header 中硬编码为 XG_MSG_TYPE_CMD */
    ret = uds_send(g_uds_sockfd, cmd, send_data, send_len);
    if (ret != XG_OK) {
        close(g_uds_sockfd);
        g_uds_sockfd = -1;
        return ret;
    }

    /* uds_recv: (sockfd, data, *len, timeout) */
    ret = uds_recv(g_uds_sockfd, recv_data, &rlen, 5000);

    /* 关闭socket，下次调用时重建 */
    close(g_uds_sockfd);
    g_uds_sockfd = -1;

    return ret;
}

/* ============================================
 * CLI上下文管理
 * ============================================ */

int xg_cli_init(xg_cli_context_t *ctx, int type, int fd)
{
    if (!ctx) return XG_ERR_INVALID_PARAM;
    memset(ctx, 0, sizeof(*ctx));
    ctx->type = type;
    /* fd 用于输出，CLI_TYPE_NET 时 fd 通常是 stdout(1)，
     * 实际读取应从 stdin(0) 读取用户输入 */
    ctx->fd = fd;
    if (type == CLI_TYPE_NET && fd == STDOUT_FILENO) {
        ctx->fd = STDIN_FILENO;  /* SSH 交互从 stdin 读取 */
    }
    ctx->mode = CLI_MODE_USER;
    ctx->priv_level = 0;
    strncpy(ctx->hostname, "Micas", sizeof(ctx->hostname) - 1);
    strncpy(ctx->cli_user, "operator", sizeof(ctx->cli_user) - 1);
    xg_cli_set_prompt(ctx);
    return XG_OK;
}

void xg_cli_deinit(xg_cli_context_t *ctx)
{
    (void)ctx;
    if (g_uds_sockfd >= 0) {
        close(g_uds_sockfd);
        g_uds_sockfd = -1;
    }
}

void xg_cli_set_prompt(xg_cli_context_t *ctx)
{
    switch (ctx->mode) {
        case CLI_MODE_USER:
            snprintf(ctx->prompt, sizeof(ctx->prompt), "%s> ", ctx->hostname);
            break;
        case CLI_MODE_PRIV:
            snprintf(ctx->prompt, sizeof(ctx->prompt), "%s# ", ctx->hostname);
            break;
        case CLI_MODE_CONFIG:
            snprintf(ctx->prompt, sizeof(ctx->prompt), "%s(config)# ", ctx->hostname);
            break;
        case CLI_MODE_CONFIG_IF:
            snprintf(ctx->prompt, sizeof(ctx->prompt), "%s(config-if)# ", ctx->hostname);
            break;
    }
}

const char* xg_cli_get_prompt(xg_cli_context_t *ctx)
{
    return ctx->prompt;
}

int xg_cli_privilege(xg_cli_context_t *ctx, const char *password)
{
    fprintf(stderr, "[CLI DEBUG] xg_cli_privilege ENTER: ctx=%p priv=%d pwd=%s\n",
            (void*)ctx, ctx ? ctx->priv_level : -1, password ? password : "(null)");
    /* 如果已登录用户且 privilege >= 10，可直接切换（无密码） */
    if (ctx && ctx->priv_level >= 10) {
        return XG_OK;
    }

    /* 否则验证 privilege 密码 */
    if (!password) return XG_ERR_AUTH_FAILED;

    char stored[64] = DEFAULT_PRIV_PASSWORD;
    FILE *fp = fopen("/mnt/UDISK/param/cli_passwd", "r");
    if (fp) {
        if (fgets(stored, sizeof(stored), fp)) {
            int len = strlen(stored);
            while (len > 0 && (stored[len-1] == '\n' || stored[len-1] == '\r')) {
                stored[--len] = '\0';
            }
        }
        fclose(fp);
    }

    if (strcmp(password, stored) == 0) {
        return XG_OK;
    }
    return XG_ERR_AUTH_FAILED;
}

int xg_cli_config(xg_cli_context_t *ctx)
{
    if (ctx->mode == CLI_MODE_PRIV) {
        ctx->mode = CLI_MODE_CONFIG;
        xg_cli_set_prompt(ctx);
    }
    return XG_OK;
}

int xg_cli_exit(xg_cli_context_t *ctx)
{
    switch (ctx->mode) {
        case CLI_MODE_CONFIG_IF:
            ctx->mode = CLI_MODE_CONFIG;
            ctx->if_name[0] = '\0';
            break;
        case CLI_MODE_CONFIG:
            ctx->mode = CLI_MODE_PRIV;
            break;
        case CLI_MODE_PRIV:
            ctx->mode = CLI_MODE_USER;
            ctx->priv_level = 0;
            break;
        default:
            break;
    }
    xg_cli_set_prompt(ctx);
    return XG_OK;
}

/* ============================================
 * 辅助函数
 * ============================================ */

static void cli_printf(xg_cli_context_t *ctx, const char *fmt, ...)
{
    char buf[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    write(ctx->fd, buf, strlen(buf));
}

static void get_timestamp(char *buf, int len)
{
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(buf, len, "%Y-%m-%d %H:%M:%S", tm_info);
}

static void cli_write_log(xg_cli_context_t *ctx, const char *cmd)
{
    char ts[64];
    get_timestamp(ts, sizeof(ts));

    mkdir("/mnt/UDISK/log", 0755);
    FILE *fp = fopen("/mnt/UDISK/log/cli_ops.log", "a");
    if (fp) {
        fprintf(fp, "[%s] [%s@%s] %s\n", ts, ctx->cli_user, ctx->hostname, cmd);
        fclose(fp);
    }
}

/* ============================================
 * CLI命令实现
 * ============================================ */

static void cli_cmd_version(xg_cli_context_t *ctx)
{
    char buf[sizeof(xg_device_info_t)] = {0};
    int ret = call_core(XG_CMD_DEV_INFO, NULL, 0, buf, sizeof(buf));

    if (ret == XG_OK) {
        xg_device_info_t *info = (xg_device_info_t*)buf;
        cli_printf(ctx, "\r\n");
        cli_printf(ctx, "  Device Model:    %s\r\n", info->model);
        cli_printf(ctx, "  Hardware Ver:    %s\r\n", info->hw_version);
        cli_printf(ctx, "  Software Ver:    %s\r\n", info->sw_version);
        cli_printf(ctx, "  Bootloader Ver:  %s\r\n", info->boot_version);
        cli_printf(ctx, "  Serial Number:   %s\r\n", info->serial);
        cli_printf(ctx, "  MAC Address:     %s\r\n", info->mac);
        cli_printf(ctx, "\r\n");
    } else {
        cli_printf(ctx, "\r\nXG1X2 Optical Switch v%s\r\n", XG1X2_VERSION_STR);
    }
}

static void cli_cmd_optical_switch(xg_cli_context_t *ctx)
{
    /* 获取完整光电开关状态 */
    xg_switch_state_t st;
    memset(&st, 0, sizeof(st));
    int ret = call_core(XG_CMD_SWITCH_STATUS, NULL, 0, (char*)&st, sizeof(st));

    if (ret == XG_OK) {
        cli_printf(ctx, "\r\n");
        cli_printf(ctx, "  Optical Switch Status\r\n");
        cli_printf(ctx, "  ========================\r\n");

        /* 光路状态 */
        const char *port_str;
        const char *status_str;
        if (st.status == XG_SWITCH_ERR) {
            port_str = "UNKNOWN (ERROR)";
            status_str = "ERROR";
        } else if (st.port == XG_SWITCH_PORT_1) {
            port_str = "1 (ACTIVE)";
            status_str = "OK";
        } else if (st.port == XG_SWITCH_PORT_2) {
            port_str = "2 (ACTIVE)";
            status_str = "OK";
        } else {
            port_str = "UNKNOWN";
            status_str = "ERROR";
        }

        cli_printf(ctx, "  Current Port:       %s\r\n", port_str);
        cli_printf(ctx, "  Status:             %s\r\n", status_str);
        cli_printf(ctx, "\r\n");

        /* 输入引脚状态（PD0/PD1）*/
        cli_printf(ctx, "  Input Pins (PD0/PD1):\r\n");
        cli_printf(ctx, "    PD0=%d (GPIO96)   PD1=%d (GPIO97)\r\n",
                   st.pd0_val, st.pd1_val);
        cli_printf(ctx, "    Note: PD0=0+PD1=1 => Port1; PD0=1+PD1=0 => Port2\r\n");
        cli_printf(ctx, "\r\n");

        /* LED 状态（低电平=亮）*/
        cli_printf(ctx, "  LED Status:\r\n");
        cli_printf(ctx, "    System (PD20): %s\r\n",
                   st.pd20_val == 0 ? "ON" : "OFF");
        cli_printf(ctx, "    Port1 LED(PD21): %s\r\n",
                   st.pd21_val == 0 ? "ON" : "OFF");
        cli_printf(ctx, "    Port2 LED(PD22): %s\r\n",
                   st.pd22_val == 0 ? "ON" : "OFF");
        cli_printf(ctx, "\r\n");

        /* 切换统计 */
        cli_printf(ctx, "  Statistics:\r\n");
        cli_printf(ctx, "    Switch Count:  %u\r\n", st.switch_count);
        if (st.last_switch_time > 0) {
            time_t t = (time_t)st.last_switch_time;
            cli_printf(ctx, "    Last Switch:   %s", ctime(&t));
        }
        cli_printf(ctx, "\r\n");
    } else {
        cli_printf(ctx, "\r\nFailed to get switch status\r\n\r\n");
    }
}

static void cli_cmd_switch(xg_cli_context_t *ctx, int port)
{
    /* 发送4字节 int（网络序） */
    uint8_t p[4];
    uint32_t v = htonl((uint32_t)port);
    p[0] = (uint8_t)((v >> 24) & 0xFF);
    p[1] = (uint8_t)((v >> 16) & 0xFF);
    p[2] = (uint8_t)((v >> 8) & 0xFF);
    p[3] = (uint8_t)(v & 0xFF);

    /* 读取响应 */
    uint8_t rsp[32];
    int rlen = sizeof(rsp);
    int ret = call_core(XG_CMD_SWITCH_SET, p, 4, rsp, rlen);
    if (ret == XG_OK) {
        cli_printf(ctx, "\r\nSwitch to port %d OK\r\n\r\n", port);
    } else {
        cli_printf(ctx, "\r\nSwitch failed\r\n\r\n");
    }
}

static void cli_cmd_sys_status(xg_cli_context_t *ctx)
{
    char buf[sizeof(xg_sys_status_t)] = {0};
    int ret = call_core(XG_CMD_SYS_STATUS, NULL, 0, buf, sizeof(buf));

    if (ret == XG_OK) {
        xg_sys_status_t *st = (xg_sys_status_t*)buf;
        long days = st->uptime / 86400;
        long hrs  = (st->uptime % 86400) / 3600;
        long mins = (st->uptime % 3600) / 60;
        long secs = st->uptime % 60;
        cli_printf(ctx, "\r\n");
        cli_printf(ctx, "  CPU Usage:    %5.1f%%\r\n", st->cpu_usage);
        cli_printf(ctx, "  Memory:       %6.1f MB / %6.1f MB (%5.1f%% used)\r\n",
                   st->mem_total - st->mem_free, st->mem_total, st->mem_usage);
        cli_printf(ctx, "  Power:        %s\r\n", st->power_status ? "OK" : "FAIL");
        cli_printf(ctx, "  Uptime:       %ld days %ld:%02ld:%02ld\r\n", days, hrs, mins, secs);
        cli_printf(ctx, "  Firmware:     XG1X2 %s\r\n", XG1X2_VERSION_STR);
        cli_printf(ctx, "  Device:       %s\r\n", XG1X2_DEVICE_MODEL);
        cli_printf(ctx, "\r\n");
    } else {
        cli_printf(ctx, "\r\nFailed to get system status\r\n\r\n");
    }
}

static void cli_cmd_log(xg_cli_context_t *ctx, int page)
{
    if (page < 1) page = 1;
    if (page > 120) page = 120;

    uint8_t param[4] = {
        (page >> 24) & 0xFF, (page >> 16) & 0xFF,
        (page >> 8) & 0xFF, page & 0xFF
    };

    char buf[8192] = {0};
    int ret = call_core(XG_CMD_LOG_GET, param, 4, buf, sizeof(buf));

    cli_printf(ctx, "\r\n=== Log Page %d ===\r\n", page);
    if (ret == XG_OK && buf[0]) {
        cli_printf(ctx, "%s", buf);
    } else {
        cli_printf(ctx, "No log available.\r\n");
    }
    cli_printf(ctx, "=== End ===\r\n\r\n");
}

/* ============================================
 * 网络工具命令（调用系统命令实现）
 * ============================================ */

/**
 * @brief Ping 命令
 * 用法: ping <host> [count]
 */
static void cli_cmd_ping(xg_cli_context_t *ctx, const char *target, int count)
{
    char cmd[256];

    if (!target || !target[0]) {
        cli_printf(ctx, "\r\n%% Usage: ping <host> [count]\r\n\r\n");
        return;
    }
    if (count <= 0) count = 4;

    cli_printf(ctx, "\r\nPING %s: 56 data bytes\r\n", target);

    /* ping 命令：popen 跨架构，x86 用 x86 ping，ARM 用 ARM ping（需 Buildroot 配置 iputils 或 busybox ping）
     * 如果 ARM 板上 ping 不存在，可替换为自定义 ICMP 实现（需 raw socket，root 权限）*/
    snprintf(cmd, sizeof(cmd), "ping -c %d -W 2 %s 2>&1", count, target);
    FILE *fp = popen(cmd, "r");
    if (!fp) {
        cli_printf(ctx, "%% ping: failed to execute\r\n\r\n");
        return;
    }

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        /* 去掉换行符 */
        int len = strlen(line);
        if (len > 0 && line[len-1] == '\n') line[len-1] = '\0';
        cli_printf(ctx, "%s\r\n", line);
    }

    int status = pclose(fp);
    int ec = WEXITSTATUS(status);
    (void)ec; /* 调试：板子上确认 exit code */
    /* ping 退出码：0=有收到包，1=100%丢包，2=错误 */
    if (ec != 0) {
        cli_printf(ctx, "--- %s ping statistics ---\r\n", target);
        cli_printf(ctx, "%d packets transmitted, 0 received\r\n\r\n", count);
    }
    cli_write_log(ctx, "ping");
}

/**
 * @brief Traceroute 命令
 * 用法: traceroute <host>
 */
static void cli_cmd_traceroute(xg_cli_context_t *ctx, const char *target)
{
    char cmd[256];

    if (!target || !target[0]) {
        cli_printf(ctx, "\r\n%% Usage: traceroute <host>\r\n\r\n");
        return;
    }

    cli_printf(ctx, "\r\ntraceroute to %s, 30 hops max\r\n", target);

    /* traceroute 命令：优先 traceroute，不存在则用 tracepath（ARM Buildroot 需配置 iputils 或 busybox）
     * 如果 ARM 板上无 traceroute，可只用 tracepath */
    snprintf(cmd, sizeof(cmd),
             "traceroute -m 30 -w 2 %s 2>&1 || tracepath -m 30 %s 2>&1",
             target, target);

    FILE *fp = popen(cmd, "r");
    if (!fp) {
        cli_printf(ctx, "%% traceroute: failed to execute\r\n\r\n");
        return;
    }

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        int len = strlen(line);
        if (len > 0 && line[len-1] == '\n') line[len-1] = '\0';
        cli_printf(ctx, "%s\r\n", line);
    }

    pclose(fp);
    cli_write_log(ctx, "traceroute");
}

/**
 * @brief SSH 到其他主机
 * 用法: ssh <user@host> [command]
 */
static void cli_cmd_ssh(xg_cli_context_t *ctx, const char *target)
{
    char cmd[512];

    if (!target || !target[0]) {
        cli_printf(ctx, "\r\n%% Usage: ssh <user@host> [command]\r\n\r\n");
        return;
    }

    /* ssh -o BatchMode=yes -o ConnectTimeout=5 <target> [command]
     * BatchMode=yes 确保不在 TTY 里询问密码
     * ConnectTimeout=5 限制连接超时 */
    snprintf(cmd, sizeof(cmd),
             "ssh -o BatchMode=yes -o StrictHostKeyChecking=no "
             "-o ConnectTimeout=5 -o LogLevel=ERROR %s 2>&1",
             target);

    cli_printf(ctx, "\r\nConnecting to %s...\r\n", target);

    FILE *fp = popen(cmd, "r");
    if (!fp) {
        cli_printf(ctx, "%% ssh: failed to execute\r\n\r\n");
        return;
    }

    char line[256];
    int found_output = 0;
    while (fgets(line, sizeof(line), fp)) {
        int len = strlen(line);
        if (len > 0 && line[len-1] == '\n') line[len-1] = '\0';
        cli_printf(ctx, "%s\r\n", line);
        found_output = 1;
    }

    int status = pclose(fp);
    if (!found_output) {
        if (WEXITSTATUS(status) == 0) {
            cli_printf(ctx, "Connection successful (no output).\r\n");
        } else {
            cli_printf(ctx, "Connection failed or timed out.\r\n");
        }
    }
    cli_printf(ctx, "\r\n");
    cli_write_log(ctx, "ssh");
}

/**
 * @brief Telnet 到其他主机
 * 用法: telnet <host> [port]
 */
static void cli_cmd_telnet(xg_cli_context_t *ctx, const char *host, const char *port_str)
{
    char cmd[256];
    int port = 23;

    if (!host || !host[0]) {
        cli_printf(ctx, "\r\n%% Usage: telnet <host> [port]\r\n\r\n");
        return;
    }
    if (port_str && port_str[0]) {
        port = atoi(port_str);
        if (port <= 0 || port > 65535) port = 23;
    }

    /* 用 bash -c 包装，确保能正确处理超时 */
    snprintf(cmd, sizeof(cmd),
             "timeout 5 sh -c 'echo \"quit\" | telnet %s %d' 2>&1",
             host, port);

    cli_printf(ctx, "\r\nConnecting to %s:%d...\r\n", host, port);

    FILE *fp = popen(cmd, "r");
    if (!fp) {
        cli_printf(ctx, "%% telnet: failed to execute\r\n\r\n");
        return;
    }

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        int len = strlen(line);
        if (len > 0 && line[len-1] == '\n') line[len-1] = '\0';
        cli_printf(ctx, "%s\r\n", line);
    }

    pclose(fp);
    cli_printf(ctx, "\r\n");
    cli_write_log(ctx, "telnet");
}

static void cli_cmd_set_hostname(xg_cli_context_t *ctx, const char *hostname)
{
    if (!hostname || !hostname[0]) {
        cli_printf(ctx, "\r\n%% Invalid hostname\r\n\r\n");
        return;
    }
    /* 发送到core配置 */
    char data[256];
    int dlen = snprintf(data, sizeof(data), "hostname%c%s", '\0', hostname);
    call_core(XG_CMD_CONFIG_SET, data, dlen + 1, NULL, 0);
    /* 同时更新本地提示符 */
    strncpy(ctx->hostname, hostname, sizeof(ctx->hostname) - 1);
    ctx->hostname[sizeof(ctx->hostname) - 1] = '\0';
    xg_cli_set_prompt(ctx);
    cli_printf(ctx, "\r\nHostname set to %s\r\n\r\n", hostname);
}

static void cli_cmd_set_password(xg_cli_context_t *ctx, const char *new_pwd)
{
    mkdir("/mnt/UDISK/param", 0755);
    FILE *fp = fopen("/mnt/UDISK/param/cli_passwd", "w");
    if (fp) {
        fprintf(fp, "%s", new_pwd && new_pwd[0] ? new_pwd : DEFAULT_PRIV_PASSWORD);
        fclose(fp);
        cli_printf(ctx, "\r\nPassword updated\r\n\r\n");
    } else {
        cli_printf(ctx, "\r\n%% Failed to update password\r\n\r\n");
    }
    (void)ctx;
}

/* ============================================
 * 通用行读取（带回显）
 * ============================================ */


/**
 * @brief 从 fd 读取一行（带回显）
 */
static int cli_read_line_echo(int fd, char *buf, int max_len)
{
    int n = 0;
    char c;

    while (n < max_len - 1) {
        ssize_t r = read(fd, &c, 1);
        if (r <= 0) return -1;

        if (c == '\r' || c == '\n') {
            /* 吞掉配对字符 */
            char next;
            struct timeval tv = {0, 100000};
            fd_set rfds;
            FD_ZERO(&rfds);
            FD_SET(fd, &rfds);
            if (select(fd + 1, &rfds, NULL, NULL, &tv) > 0) {
                read(fd, &next, 1);
            }
            write(fd, "\r\n", 2);
            break;
        }
        if (c == '\b' && n > 0) {
            write(fd, "\b \b", 3);
            n--;
            continue;
        }
        if (c == 3) return -1;  /* Ctrl-C */
        write(fd, &c, 1);  /* echo */
        buf[n++] = c;
    }
    buf[n] = '\0';
    return n;
}

/**
 * @brief 从 fd 读取一行（无回显，用于密码）
 */
static int cli_read_line_noecho(int fd, char *buf, int max_len)
{
    int n = 0;
    char c;

    /* 关闭终端回显 */
    if (isatty(fd)) {
        struct termios ts, ts_orig;
        tcgetattr(fd, &ts_orig);
        ts = ts_orig;
        ts.c_lflag &= ~(ECHO | ECHONL);
        tcsetattr(fd, TCSANOW, &ts);

        while (n < max_len - 1) {
            ssize_t r = read(fd, &c, 1);
            if (r <= 0) {
                tcsetattr(fd, TCSANOW, &ts_orig);
                return -1;
            }
            if (c == '\r' || c == '\n') {
                write(fd, "\r\n", 2);
                tcsetattr(fd, TCSANOW, &ts_orig);
                break;
            }
            if (c == '\b' && n > 0) {
                write(fd, "\b \b", 3);
                n--;
                continue;
            }
            if (c == 3) {
                tcsetattr(fd, TCSANOW, &ts_orig);
                return -1;
            }
            buf[n++] = c;
        }
        buf[n] = '\0';
        return n;
    } else {
        /* 非 TTY（如网络 socket）：不回显 */
        while (n < max_len - 1) {
            ssize_t r = read(fd, &c, 1);
            if (r <= 0) return -1;

            if (c == '\r' || c == '\n') {
                write(fd, "\r\n", 2);
                break;
            }
            buf[n++] = c;
        }
        buf[n] = '\0';
        return n;
    }
}

/**
 * @brief Cisco 风格登录流程
 * 提示输入用户名和密码，通过 UDS 向 core 验证
 * 成功后设置 ctx->username 和 ctx->priv_level
 * @return 0 成功，-1 失败（断开连接）
 */
int cli_do_login(xg_cli_context_t *ctx)
{
    fprintf(stderr, "[CLI DEBUG] cli_do_login ENTER: fd=%d ctx->priv=%d\n",
            ctx->fd, ctx->priv_level);
    char username[64] = {0};
    char password[64] = {0};
    int retries = 3;

    while (retries > 0) {
        /* 输入用户名（telnet 客户端已本地回显，服务器不回显避免双显） */
        cli_printf(ctx, "Username: ");
        {
            int un = 0;
            char uc;
            while (un < (int)sizeof(username) - 1) {
                ssize_t rr = read(ctx->fd, &uc, 1);
                if (rr <= 0) { username[0] = 0; break; }
                /* 过滤 Telnet IAC 协商码 */
                if ((unsigned char)uc == 0xFF) {
                    char iac[2];
                    if (read(ctx->fd, &iac[0], 1) <= 0) break;
                    if (read(ctx->fd, &iac[1], 1) <= 0) break;
                    continue;
                }
                if (uc == '\r' || uc == '\n') {
                    char next;
                    struct timeval tv = {0, 100000};
                    fd_set rfds; FD_ZERO(&rfds); FD_SET(ctx->fd, &rfds);
                    if (select(ctx->fd+1, &rfds, NULL, NULL, &tv) > 0)
                        read(ctx->fd, &next, 1);
                    break;
                }
                if (uc == '\b' && un > 0) { un--; continue; }
                username[un++] = uc;
            }
            username[un] = 0;
            if (un <= 0) return -1;
        }

        /* 输入密码 */
        cli_printf(ctx, "Password: ");
        if (cli_read_line_noecho(ctx->fd, password, sizeof(password)) <= 0) {
            return -1;
        }

        /* 发送给 core 验证 */
        char data[256];
        int ulen = strlen(username);
        int plen = strlen(password);
        memcpy(data, username, ulen);
        data[ulen] = '\0';
        memcpy(data + ulen + 1, password, plen);
        data[ulen + 1 + plen] = '\0';

        char rsp[128] = {0};
        uint32_t rlen = sizeof(rsp);
        int r = call_core(XG_CMD_USER_LOGIN, data, ulen + 1 + plen + 1, rsp, rlen);
        fprintf(stderr, "[CLI DEBUG] call_core returned r=%d rsp='%s'\n", r, rsp);

        if (r == XG_OK && strncmp(rsp, "LOGIN_OK:", 9) == 0) {
            /* 解析: LOGIN_OK:<privilege>:<username> */
            char *p = rsp + 9;
            int priv = atoi(p);
            p = strchr(p, ':');
            if (p) {
                p++;
                strncpy(ctx->cli_user, p, sizeof(ctx->cli_user) - 1);
            }
            ctx->priv_level = priv;
            /* 调试：打印登录后的 privilege level */
            fprintf(stderr, "[CLI DEBUG] login OK: priv=%d user=%s\n", priv, ctx->cli_user);

            cli_printf(ctx, "\r\n%% Login successful. Privilege level: %d\r\n\r\n",
                       priv);
            cli_write_log(ctx, "login");
            return 0;
        } else {
            retries--;
            cli_printf(ctx, "\r\n%% Access denied.\r\n");
            if (retries > 0) {
                cli_printf(ctx, "%% %d attempt(s) remaining.\r\n\r\n", retries);
            }
            memset(password, 0, sizeof(password));
        }
    }

    cli_printf(ctx, "\r\n%% Too many failed attempts. Goodbye.\r\n");
    return -1;
}

/* ============================================
 * CLI 主循环（串口/网络通用）
 * @param ctx CLI上下文（已初始化，包含 fd、mode、priv_level 等）
 * @note serial/net CLI 在设置好 ctx 后调用此函数
 * ============================================ */
void cli_main_loop(xg_cli_context_t *ctx)
{
    char line[256];

    /* 设置 fd（部分 ctx 初始化可能没设置） */
    /* 主循环 */
    while (1) {
        xg_cli_set_prompt(ctx);
        cli_printf(ctx, "%s", ctx->prompt);

        int len = cli_read_line_echo(ctx->fd, line, sizeof(line));
        if (len <= 0) {
            /* 读错或断开 */
            break;
        }

        /* 空行忽略 */
        if (len == 0 || (len == 1 && line[0] == '\0')) {
            continue;
        }

        /* 退出命令 */
        if (strcmp(line, "exit") == 0 || strcmp(line, "logout") == 0) {
            if (ctx->mode == CLI_MODE_USER) {
                /* 用户模式 exit = 断开 */
                break;
            } else if (ctx->mode == CLI_MODE_CONFIG || ctx->mode == CLI_MODE_CONFIG_IF) {
                /* 配置模式 exit = 退到特权模式 */
                ctx->mode = CLI_MODE_PRIV;
                xg_cli_set_prompt(ctx);
                cli_printf(ctx, "\r\n");
                continue;
            } else {
                /* 特权模式 exit = 退到用户模式（需重新登录）*/
                ctx->mode = CLI_MODE_USER;
                cli_printf(ctx, "\r\n");
                break;
            }
        }

        /* 执行命令 */
        int ret = xg_cli_exec_cmd(ctx, line);
        (void)ret;

        /* 特权模式 exit 后需重新登录 */
        if (ctx->mode == CLI_MODE_USER) {
            break;
        }
    }
}

/* ============================================
 * 主命令解析器
 * ============================================ */

static void cli_show_help(xg_cli_context_t *ctx)
{
    if (ctx->mode == CLI_MODE_USER) {
        cli_printf(ctx, "\r\n  privilege             Enter privilege mode (password required)\r\n");
        cli_printf(ctx, "  exit                  Disconnect\r\n");
        cli_printf(ctx, "  help, ?              Show this help\r\n");
    } else if (ctx->mode == CLI_MODE_PRIV) {
        cli_printf(ctx, "\r\n  === Information ===\r\n");
        cli_printf(ctx, "  display version                   Show device version\r\n");
        cli_printf(ctx, "  display current-configuration     Show running config\r\n");
        cli_printf(ctx, "  display startup-configuration      Show startup config\r\n");
        cli_printf(ctx, "  display ip interface brief        Show IP interface\r\n");
        cli_printf(ctx, "  display interface mgmt 0          Show MGMT0 details\r\n");
        cli_printf(ctx, "  display system resources           Show CPU/Memory\r\n");
        cli_printf(ctx, "  display optical-switch status      Show optical switch\r\n");
        cli_printf(ctx, "  display logging [page]            Show logs (1=latest, max 120)\r\n");
        cli_printf(ctx, "  display ntp                       Show NTP status\r\n");
        cli_printf(ctx, "  ntp sync                          Trigger NTP sync now\r\n");
        cli_printf(ctx, "  show users                        Show local user accounts\r\n");
        cli_printf(ctx, "\r\n  === Upgrade ===\r\n");
        cli_printf(ctx, "  copy scp://[user@]host:/path/file [name]   Download via SCP\r\n");
        cli_printf(ctx, "  copy tftp://host/path/file [name]           Download via TFTP\r\n");
        cli_printf(ctx, "  verify [/sha256|/md5] <filename>           Verify package\r\n");
        cli_printf(ctx, "  firmware apply <filename>                  Apply upgrade\r\n");
        cli_printf(ctx, "\r\n  === Operation ===\r\n");
        cli_printf(ctx, "  switch to {port1|port2}            Switch optical path\r\n");
        cli_printf(ctx, "  ping <host> [count]                Ping test (default 4 packets)\r\n");
        cli_printf(ctx, "  traceroute <host>                  Trace route to host\r\n");
        cli_printf(ctx, "  ssh <user@host>                   SSH to remote host\r\n");
        cli_printf(ctx, "  telnet <host> [port]              Telnet to remote host (default port 23)\r\n");
        cli_printf(ctx, "\r\n  === Config ===\r\n");
        cli_printf(ctx, "  configure terminal                 Enter config mode\r\n");
        cli_printf(ctx, "  save memory                        Save config to flash\r\n");
        cli_printf(ctx, "  reload                             Reboot system\r\n");
        cli_printf(ctx, "  delete startup-configuration        Factory reset\r\n");
        cli_printf(ctx, "\r\n  === Mode ===\r\n");
        cli_printf(ctx, "  end                         Return to privilege mode\r\n");
        cli_printf(ctx, "  exit                        Exit to user mode\r\n");
    } else if (ctx->mode == CLI_MODE_CONFIG) {
        cli_printf(ctx, "\r\n  === Interface ===\r\n");
        cli_printf(ctx, "  interface mgmt 0                  Enter MGMT0 config (config-if)\r\n");
        cli_printf(ctx, "  ip default-gateway <ip>            Set default gateway\r\n");
        cli_printf(ctx, "  no shutdown                        Enable interface\r\n");
        cli_printf(ctx, "\r\n  === Services ===\r\n");
        cli_printf(ctx, "  service ssh                        Enable SSH\r\n");
        cli_printf(ctx, "  no service ssh                     Disable SSH\r\n");
        cli_printf(ctx, "  service telnet                     Enable Telnet\r\n");
        cli_printf(ctx, "  no service telnet                 Disable Telnet\r\n");
        cli_printf(ctx, "\r\n  === SNMP ===\r\n");
        cli_printf(ctx, "  snmp-agent community <name>        Set SNMP community\r\n");
        cli_printf(ctx, "  snmp-agent host <ip> [port]       Set SNMP trap host\r\n");
        cli_printf(ctx, "  snmp-agent trap host <ip> [port]  Set SNMP Trap receiver\r\n");
        cli_printf(ctx, "  no snmp-agent                    Disable SNMP Trap\r\n");
        cli_printf(ctx, "\r\n  === System ===\r\n");
        cli_printf(ctx, "  hostname <name>                    Set hostname\r\n");
        cli_printf(ctx, "  privilege password [<pwd>]        Set privilege password\r\n");
        cli_printf(ctx, "\r\n  === NTP / Clock ===\r\n");
        cli_printf(ctx, "  ntp server <address>              Set NTP server\r\n");
        cli_printf(ctx, "  ntp enable                         Enable NTP sync\r\n");
        cli_printf(ctx, "  no ntp enable                     Disable NTP sync\r\n");
        cli_printf(ctx, "  clock timezone <tz>               Set timezone (e.g. Asia/Tokyo)\r\n");
        cli_printf(ctx, "\r\n  end, exit                          Return to privilege mode\r\n");
    }
    cli_printf(ctx, "\r\n");
}

int xg_cli_exec_cmd(xg_cli_context_t *ctx, const char *cmd_input)
{
    /* 超级调试：每个命令都打印 */
    { char dbg[64]; strncpy(dbg, cmd_input, 32); dbg[32]=0;
        fprintf(stderr, "[CLI] exec_cmd: priv=%d mode=%d cmd='%s'\n",
                ctx->priv_level, ctx->mode, dbg); }
    /* 去除前后空格 */
    while (*cmd_input == ' ') cmd_input++;
    if (!*cmd_input) return XG_OK;

    int len = strlen(cmd_input);
    while (len > 0 && (cmd_input[len-1] == ' ' || cmd_input[len-1] == '\t')) {
        len--;
    }
    if (len == 0) return XG_OK;

    /* 分词 */
    char cmd_copy[256];
    if (len >= (int)sizeof(cmd_copy)) len = sizeof(cmd_copy) - 1;
    memcpy(cmd_copy, cmd_input, len);
    cmd_copy[len] = '\0';

    char *words[16] = {0};
    int wc = 0;
    char *p = cmd_copy;
    while (*p && wc < 16) {
        while (*p == ' ') p++;
        if (!*p) break;
        words[wc++] = p;
        while (*p && *p != ' ') p++;
        if (*p) *p++ = '\0';
    }
    if (wc == 0) return XG_OK;

    /* 全部转小写（保留参数大小写）*/
    for (char *q = words[0]; *q; q++) *q = (char)tolower(*q);

    /* ==========================================
     * 用户模式
     * ========================================== */
    if (ctx->mode == CLI_MODE_USER) {
        /* 调试：打印每个命令前的 ctx 状态 */
        fprintf(stderr, "[CLI DEBUG] exec_cmd: mode=%d priv=%d cmd='%s'\n",
                ctx->mode, ctx->priv_level, words[0]);
        if (strcmp(words[0], "privilege") == 0) {
            /* 超级调试：打印进入 privilege 时的完整状态 */
            fprintf(stderr, "[CLI] privilege: ctx_priv=%d ctx_mode=%d ctx_fd=%d wc=%d\n",
                    ctx->priv_level, ctx->mode, ctx->fd, wc);
            const char *pwd = (wc >= 2) ? words[1] : NULL;
            int ret = xg_cli_privilege(ctx, pwd);
            /* 调试信息 */
            cli_printf(ctx, "\r\n%% DEBUG: priv_lv=%d pwd='%s' ret=%d\r\n",
                       ctx->priv_level, pwd ? pwd : "(null)", ret);
            if (ret == XG_OK) {
                ctx->mode = CLI_MODE_PRIV;
                ctx->priv_level = 15;
                xg_cli_set_prompt(ctx);
                cli_printf(ctx, "\r\nEntered privilege mode.\r\n");
                cli_write_log(ctx, "privilege");
                return XG_OK;  /* 成功后立即返回，避免落入privilege块 */
            } else {
                cli_printf(ctx, "\r\n%% Bad password\r\n");
            }
        } else if (strcmp(words[0], "reset") == 0 && wc >= 2 && strcmp(words[1], "password") == 0) {
            /* 隐藏命令：串口连接时可在用户模式重置特权密码为默认 */
            mkdir("/mnt/UDISK/param", 0755);
            FILE *fp = fopen("/mnt/UDISK/param/cli_passwd", "w");
            if (fp) {
                fprintf(fp, "%s", DEFAULT_PRIV_PASSWORD);
                fclose(fp);
                cli_printf(ctx, "\r\nPassword reset to default\r\n\r\n");
            } else {
                cli_printf(ctx, "\r\n%% Failed to reset password\r\n\r\n");
            }
        } else if (strcmp(words[0], "reset") == 0 && wc >= 3 && strcmp(words[1], "user") == 0) {
            /* reset user <username>: reset login password to username (serial privilege mode) */
            if (wc < 3) {
                cli_printf(ctx, "\r\n%% Usage: reset user <username>\r\n\r\n");
            } else {
                const char *target_user = words[2];
                char data[64] = {0};
                int ul = strlen(target_user);
                memcpy(data, target_user, ul);
                char rsp[64];
                uint32_t rlen = sizeof(rsp);
                call_core(XG_CMD_USER_RESET, data, ul + 1, rsp, rlen);
                cli_printf(ctx, "\r\n%s\r\n\r\n", rsp);
                cli_write_log(ctx, "reset user *");
            }
        } else if (strcmp(words[0], "exit") == 0 || strcmp(words[0], "quit") == 0) {
            return -1;
        } else if (strcmp(words[0], "help") == 0 || strcmp(words[0], "?") == 0) {
            cli_show_help(ctx);
        } else {
            cli_printf(ctx, "\r\n%% Unknown command: %s\r\n\r\n", words[0]);
        }
        return XG_OK;
    }

    /* ==========================================
     * 特权模式
     * ========================================== */
    if (ctx->mode == CLI_MODE_PRIV) {
        const char *cmd = words[0];

        if (strcmp(cmd, "exit") == 0 || strcmp(cmd, "quit") == 0) {
            xg_cli_exit(ctx);
        } else if (strcmp(cmd, "end") == 0) {
            /* 已在特权模式，无操作 */
        } else if (strcmp(cmd, "configure") == 0 && wc >= 2 && strcmp(words[1], "terminal") == 0) {
            xg_cli_config(ctx);
            cli_printf(ctx, "\r\nEntered configuration mode.\r\n");
        } else if (strcmp(cmd, "display") == 0 || strcmp(cmd, "show") == 0) {
            if (wc < 2) { cli_show_help(ctx); }
            else if (strcmp(words[1], "version") == 0) { cli_cmd_version(ctx); }
            else if (strcmp(words[1], "users") == 0) {
                /* 通过 UDS 从 core 获取用户列表（CLI 进程不直接加载用户文件） */
                char buf[4096];
                uint32_t rlen = sizeof(buf);
                int r = call_core(XG_CMD_USER_LIST, NULL, 0, buf, rlen);
                cli_printf(ctx, "\r\n");
                cli_printf(ctx, "User             Privilege  Status\r\n");
                cli_printf(ctx, "--------------------------------------\r\n");
                if (r == XG_OK && rlen > 0) {
                    int n = rlen / sizeof(xg_user_t);
                    xg_user_t *users = (xg_user_t *)buf;
                    for (int i = 0; i < n; i++) {
                        if (!users[i].active) continue;
                        cli_printf(ctx, "%-17s %-6d     active\r\n",
                                   users[i].username, users[i].privilege);
                    }
                } else {
                    cli_printf(ctx, "  (no users loaded)\r\n");
                }
                cli_printf(ctx, "\r\n");
            }
            else if ((strcmp(words[1], "optical-switch") == 0) &&
                     (wc < 3 || strcmp(words[2], "status") == 0)) {
                cli_cmd_optical_switch(ctx);
            } else if (strcmp(words[1], "system") == 0 && wc >= 3 &&
                       strcmp(words[2], "resources") == 0) {
                cli_cmd_sys_status(ctx);
            } else if (strcmp(words[1], "interface") == 0 && wc >= 3 &&
                       strcmp(words[2], "mgmt") == 0 && (wc < 4 || strcmp(words[3], "0") == 0)) {
                /* display interface mgmt 0 */
                char ip_buf[64] = {0};
                char nm_buf[64] = {0};
                char gw_buf[64] = {0};
                char status_buf[64] = {0};
                call_core(XG_CMD_CONFIG_GET, "ip", 2, ip_buf, sizeof(ip_buf));
                call_core(XG_CMD_CONFIG_GET, "netmask", 7, nm_buf, sizeof(nm_buf));
                call_core(XG_CMD_CONFIG_GET, "gateway", 8, gw_buf, sizeof(gw_buf));
                /* 获取接口状态（模拟） */
                snprintf(status_buf, sizeof(status_buf), "up");
                cli_printf(ctx, "\r\nInterface MGMT0\r\n");
                cli_printf(ctx, "  IP Address:       %s/%s\r\n",
                           ip_buf[0] ? ip_buf : "192.168.5.88",
                           nm_buf[0] ? nm_buf : "255.255.255.0");
                if (gw_buf[0])
                    cli_printf(ctx, "  Default Gateway:  %s\r\n", gw_buf);
                cli_printf(ctx, "  Status:           %s\r\n", status_buf);
                cli_printf(ctx, "  Hardware:         Ethernet, MAC: 00:11:22:33:44:55\r\n");
                cli_printf(ctx, "  MTU:              1500\r\n");
                cli_printf(ctx, "\r\n");
            } else if (strcmp(words[1], "ip") == 0 && wc >= 3 &&
                       strcmp(words[2], "interface") == 0) {
                /* display ip interface brief */
                char ip_buf[64] = {0};
                call_core(XG_CMD_CONFIG_GET, "ip", 2, ip_buf, sizeof(ip_buf));
                cli_printf(ctx, "\r\nInterface     IP Address      Status    Protocol\r\n");
                cli_printf(ctx, "MGMT0         %-14s up        up\r\n\r\n",
                           ip_buf[0] ? ip_buf : "192.168.5.88");
            } else if (strcmp(words[1], "logging") == 0 || strcmp(words[1], "syslog") == 0) {
                int page = 1;
                if (wc >= 3 && atoi(words[2]) > 0) page = atoi(words[2]);
                cli_cmd_log(ctx, page);
            } else if (strcmp(words[1], "current-configuration") == 0 ||
                       strcmp(words[1], "current-config") == 0) {
                cli_printf(ctx, "\r\n! Current Configuration\r\n");
                cli_printf(ctx, "! Last updated: (running config)\r\n");
                cli_printf(ctx, "\r\n");
                /* Hostname */
                cli_printf(ctx, "hostname %s\r\n", ctx->hostname);
                /* Interface MGMT0 - IP */
                char ip_buf[32] = {0}, nm_buf[32] = {0}, gw_buf[32] = {0};
                call_core(XG_CMD_CONFIG_GET, "ip", 2, ip_buf, sizeof(ip_buf));
                call_core(XG_CMD_CONFIG_GET, "netmask", 7, nm_buf, sizeof(nm_buf));
                if (ip_buf[0]) {
                    cli_printf(ctx, "interface mgmt 0\r\n");
                    cli_printf(ctx, " ip address %s %s\r\n", ip_buf, nm_buf[0] ? nm_buf : "255.255.255.0");
                    cli_printf(ctx, " no shutdown\r\n");
                    cli_printf(ctx, " exit\r\n");
                }
                /* Gateway */
                call_core(XG_CMD_CONFIG_GET, "gateway", 8, gw_buf, sizeof(gw_buf));
                if (gw_buf[0]) {
                    cli_printf(ctx, "ip default-gateway %s\r\n", gw_buf);
                }
                /* SSH / Telnet */
                char val_buf[32] = {0};
                call_core(XG_CMD_CONFIG_GET, "ssh", 3, val_buf, sizeof(val_buf));
                int ssh_on = atoi(val_buf);
                memset(val_buf, 0, sizeof(val_buf));
                call_core(XG_CMD_CONFIG_GET, "telnet", 6, val_buf, sizeof(val_buf));
                int telnet_on = atoi(val_buf);
                cli_printf(ctx, "%s service ssh\r\n", ssh_on ? "" : "no ");
                cli_printf(ctx, "%s service telnet\r\n", telnet_on ? "" : "no ");
                /* SNMP */
                memset(val_buf, 0, sizeof(val_buf));
                call_core(XG_CMD_CONFIG_GET, "snmp_community", 12, val_buf, sizeof(val_buf));
                if (val_buf[0]) {
                    cli_printf(ctx, "snmp-agent community %s\r\n", val_buf);
                }
                /* Privilege password */
                cli_printf(ctx, "privilege password ****\r\n");
                cli_printf(ctx, "\r\n");
            } else if (strcmp(words[1], "startup-configuration") == 0 ||
                       strcmp(words[1], "startup-config") == 0) {
                /* 从持久化 JSON 文件读取并格式化输出（与 current-config 格式一致） */
                FILE *fp = fopen("/mnt/UDISK/param/config.json", "r");
                if (fp) {
                    char content[4096] = {0};
                    size_t r = fread(content, 1, sizeof(content) - 1, fp);
                    fclose(fp);
                    if (r > 0) {
                        content[r] = '\0';
                        cli_printf(ctx, "\r\n! Startup Configuration\r\n");
                        cli_printf(ctx, "! Source: /mnt/UDISK/param/config.json\r\n\r\n");
                        /* 提取各字段 */
                        char val[128];
                        /* hostname */
                        {
                            const char *field = "\"hostname\"";
                            char *p = strstr(content, field);
                            if (p) {
                                char *q = p + strlen(field);
                                while (*q && (*q == ':' || *q == ' ' || *q == '"')) q++;
                                char *end = q; while (*end && *end != '"' && *end != ',') end++;
                                int len = end - q;
                                if (len > 0 && len < (int)sizeof(val)) {
                                    memcpy(val, q, len); val[len] = '\0';
                                    cli_printf(ctx, "hostname %s\r\n", val);
                                }
                            }
                        }
                        /* ip + netmask */
                        {
                            const char *field = "\"ip\"";
                            char *p = strstr(content, field);
                            if (p) {
                                char *q = p + strlen(field);
                                while (*q && (*q == ':' || *q == ' ' || *q == '"')) q++;
                                char *end = q; while (*end && *end != '"' && *end != ',') end++;
                                int len = end - q;
                                if (len > 0 && len < (int)sizeof(val)) {
                                    memcpy(val, q, len); val[len] = '\0';
                                    /* 找 netmask */
                                    char val2[32] = {0};
                                    char *p2 = strstr(content, "\"netmask\"");
                                    if (p2) {
                                        char *q2 = p2 + strlen("\"netmask\"");
                                        while (*q2 && (*q2 == ':' || *q2 == ' ' || *q2 == '"')) q2++;
                                        char *end2 = q2; while (*end2 && *end2 != '"' && *end2 != ',') end2++;
                                        int len2 = end2 - q2;
                                        if (len2 > 0 && len2 < (int)sizeof(val2)) {
                                            memcpy(val2, q2, len2); val2[len2] = '\0';
                                            cli_printf(ctx, "interface mgmt 0\r\n");
                                            cli_printf(ctx, " ip address %s %s\r\n", val, val2);
                                            cli_printf(ctx, " no shutdown\r\n");
                                            cli_printf(ctx, " exit\r\n");
                                        }
                                    }
                                }
                            }
                        }
                        /* gateway */
                        {
                            const char *field = "\"gateway\"";
                            char *p = strstr(content, field);
                            if (p) {
                                char *q = p + strlen(field);
                                while (*q && (*q == ':' || *q == ' ' || *q == '"')) q++;
                                char *end = q; while (*end && *end != '"' && *end != ',') end++;
                                int len = end - q;
                                if (len > 0 && len < (int)sizeof(val)) {
                                    memcpy(val, q, len); val[len] = '\0';
                                    cli_printf(ctx, "ip default-gateway %s\r\n", val);
                                }
                            }
                        }
                        /* ssh_enabled */
                        {
                            char *p = strstr(content, "\"ssh_enabled\"");
                            if (p) {
                                while (*p && *p != ':') p++;
                                while (*p && (*p == ':' || *p == ' ')) p++;
                                cli_printf(ctx, "%s service ssh\r\n", (*p == '1' || *p == 't') ? "" : "no ");
                            } else {
                                cli_printf(ctx, "no service ssh\r\n");
                            }
                        }
                        /* telnet_enabled */
                        {
                            char *p = strstr(content, "\"telnet_enabled\"");
                            if (p) {
                                while (*p && *p != ':') p++;
                                while (*p && (*p == ':' || *p == ' ')) p++;
                                cli_printf(ctx, "%s service telnet\r\n", (*p == '1' || *p == 't') ? "" : "no ");
                            } else {
                                cli_printf(ctx, "no service telnet\r\n");
                            }
                        }
                        /* snmp_community */
                        {
                            char *p = strstr(content, "\"snmp_community\"");
                            if (p) {
                                char *q = p + strlen("\"snmp_community\"");
                                while (*q && (*q == ':' || *q == ' ' || *q == '"')) q++;
                                char *end = q; while (*end && *end != '"' && *end != ',') end++;
                                int len = end - q;
                                if (len > 0 && len < (int)sizeof(val)) {
                                    memcpy(val, q, len); val[len] = '\0';
                                    cli_printf(ctx, "snmp-agent community %s\r\n", val);
                                }
                            }
                        }
                        cli_printf(ctx, "privilege password ****\r\n");
                        cli_printf(ctx, "\r\n");
                    }
                } else {
                    cli_printf(ctx, "\r\n! Startup Configuration (empty)\r\n");
                    cli_printf(ctx, "! No saved configuration found\r\n\r\n");
                }
            } else {
                cli_printf(ctx, "\r\n%% Unknown display: %s\r\n\r\n", words[1]);
            }
        } else if (strcmp(cmd, "switch") == 0 && wc >= 3 && strcmp(words[1], "to") == 0) {
            if (strcmp(words[2], "port1") == 0) {
                cli_cmd_switch(ctx, 1);
                cli_write_log(ctx, "switch to port1");
            } else if (strcmp(words[2], "port2") == 0) {
                cli_cmd_switch(ctx, 2);
                cli_write_log(ctx, "switch to port2");
            } else {
                cli_printf(ctx, "\r\n%% Invalid port: %s\r\n\r\n", words[2]);
            }
        } else if (strcmp(cmd, "save") == 0 && wc >= 2 && strcmp(words[1], "memory") == 0) {
            int ret = call_core(XG_CMD_CONFIG_SAVE, NULL, 0, NULL, 0);
            cli_printf(ctx, "\r\n%s\r\n\r\n", ret == XG_OK ? "Configuration saved" : "Save failed");
            cli_write_log(ctx, "save memory");
        } else if (strcmp(cmd, "reload") == 0 || strcmp(cmd, "reboot") == 0) {
            cli_printf(ctx, "\r\nSystem will reboot...\r\n\r\n");
            call_core(XG_CMD_SYS_REBOOT, NULL, 0, NULL, 0);
            cli_write_log(ctx, "reload");
        } else if (strcmp(cmd, "ntp") == 0 && wc >= 2 &&
                   strcmp(words[1], "sync") == 0) {
            cli_printf(ctx, "\r\nNTP sync triggered...\r\n");
            call_core(XG_CMD_NTP_SYNC, NULL, 0, NULL, NULL);
            cli_printf(ctx, "(Check status with 'display ntp' after a few seconds)\r\n\r\n");
            cli_write_log(ctx, "ntp sync");
        } else if (strcmp(cmd, "delete") == 0 && wc >= 2 &&
                   (strcmp(words[1], "startup-configuration") == 0 ||
                    strcmp(words[1], "startup-config") == 0)) {
            cli_printf(ctx, "\r\nRestoring factory defaults...\r\n\r\n");
            call_core(XG_CMD_CONFIG_RESET, NULL, 0, NULL, 0);
            cli_write_log(ctx, "delete startup-configuration");
        } else if (strcmp(cmd, "reset") == 0 && wc >= 2 && strcmp(words[1], "factory") == 0) {
            /* reset factory - restore factory defaults (serial privilege mode only) */
            cli_printf(ctx, "\r\nRestoring factory defaults...\r\n\r\n");
            call_core(XG_CMD_CONFIG_RESET, NULL, 0, NULL, 0);
            cli_write_log(ctx, "reset factory");
        } else if (strcmp(cmd, "ping") == 0 && wc >= 2) {
            int count = 4;
            if (wc >= 3) count = atoi(words[2]);
            cli_cmd_ping(ctx, words[1], count);
        } else if (strcmp(cmd, "traceroute") == 0 && wc >= 2) {
            cli_cmd_traceroute(ctx, words[1]);
        } else if (strcmp(cmd, "ssh") == 0 && wc >= 2) {
            cli_cmd_ssh(ctx, words[1]);
        } else if (strcmp(cmd, "telnet") == 0 && wc >= 2) {
            const char *port = (wc >= 3) ? words[2] : "23";
            cli_cmd_telnet(ctx, words[1], port);
        } else if (strcmp(cmd, "copy") == 0 && wc >= 2) {
            /* copy scp://[user[:pass]@]host:/path/file localname
             * copy tftp://host/path/file localname */
            const char *url = words[1];
            const char *localname = (wc >= 3) ? words[2] : NULL;
            char data[512];
            int urllen = strlen(url);
            int dlen = 0;
            memcpy(data, url, urllen);
            data[urllen] = '\0';
            dlen = urllen + 1;
            if (localname) {
                int ln = strlen(localname);
                memcpy(data + dlen, localname, ln);
                data[dlen + ln] = '\0';
                dlen += ln + 1;
            }
            cli_printf(ctx, "\r\nDownloading firmware package...\r\n");
            cli_printf(ctx, "  URL: %s\r\n", url);
            if (localname) cli_printf(ctx, "  Save as: %s\r\n", localname);
            cli_printf(ctx, "\r\n");
            char rsp[64];
            uint32_t rlen = sizeof(rsp);
            int r = call_core(XG_CMD_FW_TRANSFER, data, dlen, rsp, rlen);
            if (r == XG_OK) {
                cli_printf(ctx, "  Result: %s\r\n\r\n", rsp);
            } else {
                cli_printf(ctx, "  %% Download failed\r\n\r\n");
            }
            cli_write_log(ctx, "copy *");
        } else if (strcmp(cmd, "verify") == 0 && wc >= 2) {
            /* verify [/sha256|/md5] <file> */
            xg_upg_hash_type_t ht = XG_UPG_HASH_SHA256;
            const char *filepath = NULL;

            if (strcmp(words[1], "/sha256") == 0 && wc >= 3) {
                ht = XG_UPG_HASH_SHA256;
                filepath = words[2];
            } else if (strcmp(words[1], "/md5") == 0 && wc >= 3) {
                ht = XG_UPG_HASH_MD5;
                filepath = words[2];
            } else {
                /* 假设没有 hash type 前缀时使用 SHA256 */
                ht = XG_UPG_HASH_SHA256;
                filepath = words[1];
            }

            /* 发送 verify 命令：filepath\0 + hash_type + expected_hash\0 */
            char data[512] = {0};
            int dlen = 0;
            int fp_len = strlen(filepath);
            memcpy(data + dlen, filepath, fp_len);
            dlen += fp_len + 1;
            data[dlen++] = (char)ht;  /* hash type */
            data[dlen++] = '\0';       /* expected (empty = skip) */
            data[dlen++] = '\0';

            cli_printf(ctx, "\r\nVerifying firmware package...\r\n");
            cli_printf(ctx, "  File: %s\r\n", filepath);
            cli_printf(ctx, "  Type: %s\r\n", ht == XG_UPG_HASH_SHA256 ? "SHA256" : "MD5");
            cli_printf(ctx, "\r\n");
            char rsp[64];
            uint32_t rlen = sizeof(rsp);
            int r = call_core(XG_CMD_FW_VERIFY, data, dlen, rsp, rlen);
            if (r == XG_OK) {
                cli_printf(ctx, "  Result: %s\r\n\r\n", rsp);
            } else {
                cli_printf(ctx, "  %% Verify failed\r\n\r\n");
            }
            cli_write_log(ctx, "verify *");
        } else if (strcmp(cmd, "firmware") == 0 && wc >= 2 &&
                   strcmp(words[1], "apply") == 0 && wc >= 3) {
            /* firmware apply <filename> */
            const char *filepath = words[2];
            char data[256];
            int dlen = snprintf(data, sizeof(data), "%s", filepath);

            cli_printf(ctx, "\r\nApplying firmware upgrade...\r\n");
            cli_printf(ctx, "  File: %s\r\n", filepath);
            cli_printf(ctx, "\r\n");
            char rsp[64];
            uint32_t rlen = sizeof(rsp);
            int r = call_core(XG_CMD_FW_APPLY, data, dlen + 1, rsp, rlen);
            if (r == XG_OK) {
                cli_printf(ctx, "  Result: %s\r\n\r\n", rsp);
                cli_printf(ctx, "Upgrade completed. Reboot now? [Y/N]: ");
                /* 提示用户输入 Y/N 重启 */
                /* reboot 命令已在 reload 处理 */
            } else {
                cli_printf(ctx, "  %% Apply failed\r\n\r\n");
            }
            cli_write_log(ctx, "firmware apply *");
        } else if (strcmp(cmd, "help") == 0 || strcmp(cmd, "?") == 0) {
            cli_show_help(ctx);
        } else {
            cli_printf(ctx, "\r\n%% Unknown command: %s\r\n\r\n", words[0]);
        }
        return XG_OK;
    }

    /* ==========================================
     * 配置模式
     * ========================================== */
    if (ctx->mode == CLI_MODE_CONFIG) {
        const char *cmd = words[0];

        if (strcmp(cmd, "end") == 0) {
            /* end: 直接退回 privilege 模式（忽略当前子配置模式）*/
            while (ctx->mode > CLI_MODE_PRIV) {
                xg_cli_exit(ctx);
            }
            cli_printf(ctx, "\r\nExited configuration mode.\r\n");
        } else if (strcmp(cmd, "exit") == 0) {
            xg_cli_exit(ctx);
            if (ctx->mode == CLI_MODE_PRIV) {
                cli_printf(ctx, "\r\nExited configuration mode.\r\n");
            }
        } else if (strcmp(cmd, "hostname") == 0 && wc >= 2) {
            cli_cmd_set_hostname(ctx, words[1]);
            cli_write_log(ctx, cmd_copy);
        } else if (strcmp(cmd, "username") == 0 && wc >= 2) {
            /* username <name> privilege <level> secret <password>
             * no username <name> */
            if (strcmp(words[1], "no") == 0 && wc >= 3) {
                /* no username <name> */
                const char *uname = words[2];
                char data[64];
                int dlen = snprintf(data, sizeof(data), "%s", uname);
                char rsp[64];
                uint32_t rlen = sizeof(rsp);
                int r = call_core(XG_CMD_USER_DEL, data, dlen + 1, rsp, rlen);
                cli_printf(ctx, "\r\n%s\r\n\r\n", rsp);
                cli_write_log(ctx, "no username *");
            } else {
                /* username <name> privilege <level> secret <password> */
                if (wc < 6 || strcmp(words[2], "privilege") != 0 ||
                    strcmp(words[4], "secret") != 0) {
                    cli_printf(ctx, "\r\n%% Usage: username <name> privilege <0-15> secret <password>\r\n");
                    cli_printf(ctx, "       no username <name>\r\n\r\n");
                } else {
                    const char *uname = words[1];
                    int priv = atoi(words[3]);
                    const char *pwd = words[5];
                    char data[256];
                    int ulen = strlen(uname);
                    int plen = strlen(pwd);
                    memcpy(data, uname, ulen);
                    data[ulen] = '\0';
                    memcpy(data + ulen + 1, pwd, plen);
                    data[ulen + 1 + plen] = '\0';
                    data[ulen + 1 + plen + 1] = (char)(priv & 0xFF);
                    data[ulen + 1 + plen + 2] = '\0';
                    char rsp[64];
                    uint32_t rlen = sizeof(rsp);
                    int r = call_core(XG_CMD_USER_ADD, data,
                                     ulen + 1 + plen + 1 + 1 + 1, rsp, rlen);
                    cli_printf(ctx, "\r\n%s\r\n", rsp);
                    cli_write_log(ctx, "username *");
                }
            }
        } else if (strcmp(cmd, "display") == 0 || strcmp(cmd, "show") == 0) {
            if (wc < 2) {
                cli_show_help(ctx);
            } else if (strcmp(words[1], "version") == 0) {
                cli_cmd_version(ctx);
            } else if (strcmp(words[1], "system") == 0 && wc >= 3 &&
                       strcmp(words[2], "resources") == 0) {
                cli_cmd_sys_status(ctx);
            } else if (strcmp(words[1], "interface") == 0 && wc >= 3 &&
                       strcmp(words[2], "mgmt") == 0 && (wc < 4 || strcmp(words[3], "0") == 0)) {
                char ip_buf[64] = {0}, nm_buf[64] = {0}, gw_buf[64] = {0};
                call_core(XG_CMD_CONFIG_GET, "ip", 2, ip_buf, sizeof(ip_buf));
                call_core(XG_CMD_CONFIG_GET, "netmask", 7, nm_buf, sizeof(nm_buf));
                call_core(XG_CMD_CONFIG_GET, "gateway", 8, gw_buf, sizeof(gw_buf));
                cli_printf(ctx, "\r\nInterface MGMT0\r\n");
                cli_printf(ctx, "  IP Address:       %s/%s\r\n",
                           ip_buf[0] ? ip_buf : "192.168.5.88",
                           nm_buf[0] ? nm_buf : "255.255.255.0");
                if (gw_buf[0])
                    cli_printf(ctx, "  Default Gateway:  %s\r\n", gw_buf);
                cli_printf(ctx, "  Status:           up\r\n");
                cli_printf(ctx, "  Hardware:         Ethernet, MAC: 00:11:22:33:44:55\r\n");
                cli_printf(ctx, "  MTU:              1500\r\n\r\n");
            } else if (strcmp(words[1], "ip") == 0 && wc >= 3 &&
                       strcmp(words[2], "interface") == 0) {
                char ip_buf[64] = {0};
                call_core(XG_CMD_CONFIG_GET, "ip", 2, ip_buf, sizeof(ip_buf));
                cli_printf(ctx, "\r\nInterface     IP Address      Status    Protocol\r\n");
                cli_printf(ctx, "MGMT0         %-14s up        up\r\n\r\n",
                           ip_buf[0] ? ip_buf : "192.168.5.88");
            } else if (strcmp(words[1], "optical-switch") == 0) {
                cli_cmd_optical_switch(ctx);
        } else if (strcmp(words[1], "vlan") == 0) {
                /* display vlan - 从 core 获取 VLAN 配置并显示 */
                char buf[sizeof(xg_vlan_config_t)];
                int r = call_core(XG_CMD_VLAN_GET, NULL, 0, buf, sizeof(buf));
                cli_printf(ctx, "\r\nVLAN Information\r\n");
                if (r == XG_OK) {
                    xg_vlan_config_t *vc = (xg_vlan_config_t*)buf;
                    cli_printf(ctx, "  VLAN Status:  %s\r\n",
                               vc->enabled ? "Enabled" : "Disabled");
                    cli_printf(ctx, "  Port Mode:    %s\r\n",
                               vc->port_mode == 1 ? "Access" :
                               vc->port_mode == 2 ? "Trunk" : "Hybrid");
                    cli_printf(ctx, "  Mgmt VLAN:    %d\r\n", vc->mgmt_vid);
                    cli_printf(ctx, "\r\n  VID   Name              Status   Ports\r\n");
                    cli_printf(ctx, "  ----- ---------------- ------- ------------\r\n");
                    for (int i = 0; i < vc->num_vlans && vc->entries[i].active; i++) {
                        xg_vlan_entry_t *e = &vc->entries[i];
                        int port_count = 0;
                        char ports[32] = {0};
                        if (e->port_mask & 0x01) { snprintf(ports+strlen(ports), sizeof(ports)-strlen(ports), "MGMT0 "); port_count++; }
                        if (e->port_mask & 0x02) { snprintf(ports+strlen(ports), sizeof(ports)-strlen(ports), "P1 "); port_count++; }
                        if (e->port_mask & 0x04) { snprintf(ports+strlen(ports), sizeof(ports)-strlen(ports), "P2 "); port_count++; }
                        if (port_count == 0) strncpy(ports, "none", sizeof(ports)-1);
                        cli_printf(ctx, "  %-5d %-16s %-7s %s\r\n",
                                   e->vid, e->name,
                                   e->active ? "active" : "inactive",
                                   ports);
                    }
                    cli_printf(ctx, "\r\n  Total VLANs: %d (Max: %d)\r\n\r\n",
                               vc->num_vlans, XG_VLAN_MAX_ENTRIES);
                } else {
                    cli_printf(ctx, "\r\n  No VLAN configured\r\n\r\n");
                }
            } else if (strcmp(words[1], "logging") == 0 || strcmp(words[1], "syslog") == 0) {
                int page = 1;
                if (wc >= 3 && atoi(words[2]) > 0) page = atoi(words[2]);
                cli_cmd_log(ctx, page);
            } else if (strcmp(words[1], "users") == 0) {
                /* 显示本地用户列表 */
                xg_user_t users[XG_MAX_USERS];
                int n = xg_config_list_users(users, XG_MAX_USERS);
                cli_printf(ctx, "\r\n");
                cli_printf(ctx, "User             Privilege  Status\r\n");
                cli_printf(ctx, "--------------------------------------\r\n");
                for (int i = 0; i < n; i++) {
                    if (!users[i].active) continue;
                    cli_printf(ctx, "%-17s %-6d     active\r\n",
                               users[i].username, users[i].privilege);
                }
                cli_printf(ctx, "\r\n");
            } else if (strcmp(words[1], "ntp") == 0) {
                /* 从 core 获取 NTP 状态 */
                char buf[256] = {0};
                uint32_t rlen = sizeof(buf);
                int r = call_core(XG_CMD_NTP_GET_INFO, NULL, 0, buf, rlen);
                cli_printf(ctx, "\r\nNTP Status:\r\n");
                if (r == XG_OK && buf[0]) {
                    /* 解析 xg_ntp_info_t 结构（简单显示原始值）*/
                    /* 结构: server[64]+timezone[32]+enabled+synced+interval+offset+last_sync+retry+state */
                    const char *server = buf;
                    const char *tz = buf + 64;
                    int enabled = *(int*)(buf + 96);
                    int synced  = *(int*)(buf + 100);
                    int offset  = *(int*)(buf + 108);
                    time_t last = *(time_t*)(buf + 112);
                    int state   = *(int*)(buf + 120);
                    cli_printf(ctx, "  NTP Server:    %s\r\n", server);
                    cli_printf(ctx, "  Timezone:      %s\r\n", tz);
                    cli_printf(ctx, "  Enabled:       %s\r\n", enabled ? "Yes" : "No");
                    cli_printf(ctx, "  Synced:        %s\r\n", synced ? "Yes" : "No");
                    const char *state_str[] = {"Idle","Syncing","OK","Failed","Disabled"};
                    cli_printf(ctx, "  State:         %s\r\n", state_str[(state >= 0 && state <= 4) ? state : 0]);
                    cli_printf(ctx, "  Offset:        %d ms\r\n", offset);
                    if (last > 0) {
                        char ts[64];
                        struct tm *tm = localtime(&last);
                        strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", tm);
                        cli_printf(ctx, "  Last Sync:     %s\r\n", ts);
                    } else {
                        cli_printf(ctx, "  Last Sync:     Never\r\n");
                    }
                } else {
                    /* fallback: 从配置读 */
                    char val[64] = {0};
                    call_core(XG_CMD_CONFIG_GET, "ntp", 3, val, sizeof(val));
                    char val2[32] = {0};
                    call_core(XG_CMD_CONFIG_GET, "timezone", 8, val2, sizeof(val2));
                    cli_printf(ctx, "  NTP Server:    %s\r\n", val[0] ? val : "not configured");
                    cli_printf(ctx, "  Timezone:      %s\r\n", val2[0] ? val2 : "not configured");
                    cli_printf(ctx, "  Status:        Run 'ntp sync' to trigger\r\n");
                }
                cli_printf(ctx, "\r\n");
            } else {
                cli_printf(ctx, "\r\n%% Unknown display: %s\r\n\r\n", words[1]);
            }
        } else if (strcmp(cmd, "vlan") == 0 && wc >= 2) {
            /* vlan <vid> - 创建 VLAN */
            uint16_t vid = (uint16_t)atoi(words[1]);
            if (vid == 0 || vid > 4094) {
                cli_printf(ctx, "\r\n%% Invalid VLAN ID (1-4094)\r\n\r\n");
            } else {
                char data[32];
                int dlen = snprintf(data, sizeof(data), "create:%d", vid);
                int r = call_core(XG_CMD_VLAN_SET, data, dlen, NULL, 0);
                if (r == XG_OK) {
                    cli_printf(ctx, "\r\nVLAN %d created\r\n\r\n", vid);
                    cli_write_log(ctx, "vlan create *");
                } else if (r == XG_ERR_ALREADY_EXISTS) {
                    cli_printf(ctx, "\r\n%% VLAN %d already exists\r\n\r\n", vid);
                } else {
                    cli_printf(ctx, "\r\n%% Failed to create VLAN %d\r\n\r\n", vid);
                }
            }
        } else if (strcmp(cmd, "no") == 0 && wc >= 3 && strcmp(words[1], "vlan") == 0) {
            /* no vlan <vid> - 删除 VLAN */
            uint16_t vid = (uint16_t)atoi(words[2]);
            if (vid == 1) {
                cli_printf(ctx, "\r\n%% Cannot delete default VLAN 1\r\n\r\n");
            } else {
                char data[32];
                int dlen = snprintf(data, sizeof(data), "delete:%d", vid);
                int r = call_core(XG_CMD_VLAN_SET, data, dlen, NULL, 0);
                if (r == XG_OK) {
                    cli_printf(ctx, "\r\nVLAN %d deleted\r\n\r\n", vid);
                    cli_write_log(ctx, "no vlan *");
                } else if (r == XG_ERR_NOT_FOUND) {
                    cli_printf(ctx, "\r\n%% VLAN %d not found\r\n\r\n", vid);
                } else {
                    cli_printf(ctx, "\r\n%% Failed to delete VLAN %d\r\n\r\n", vid);
                }
            }
        } else if (strcmp(cmd, "switchport") == 0 && wc >= 2) {
            /* switchport mode access|trunk|hybrid */
            if (strcmp(words[1], "mode") == 0 && wc >= 3) {
                if (strcmp(words[2], "access") == 0) {
                    char data[32];
                    int dlen = snprintf(data, sizeof(data), "port:0:1:1");
                    call_core(XG_CMD_VLAN_SET, data, dlen, NULL, 0);
                    cli_printf(ctx, "\r\nPort mode set to Access, PVID=1\r\n\r\n");
                    cli_write_log(ctx, "switchport mode access");
                } else if (strcmp(words[2], "trunk") == 0) {
                    char data[32];
                    int dlen = snprintf(data, sizeof(data), "port:0:1:2");
                    call_core(XG_CMD_VLAN_SET, data, dlen, NULL, 0);
                    cli_printf(ctx, "\r\nPort mode set to Trunk, native PVID=1\r\n\r\n");
                    cli_write_log(ctx, "switchport mode trunk");
                } else if (strcmp(words[2], "hybrid") == 0) {
                    char data[32];
                    int dlen = snprintf(data, sizeof(data), "port:0:1:0");
                    call_core(XG_CMD_VLAN_SET, data, dlen, NULL, 0);
                    cli_printf(ctx, "\r\nPort mode set to Hybrid\r\n\r\n");
                    cli_write_log(ctx, "switchport mode hybrid");
                } else {
                    cli_printf(ctx, "\r\n%% Unknown switchport mode: %s\r\n\r\n", words[2]);
                }
            } else if (strcmp(words[1], "access") == 0 && wc >= 4 && strcmp(words[2], "vlan") == 0) {
                /* switchport access vlan <vid> */
                uint16_t vid = (uint16_t)atoi(words[3]);
                char data[32];
                int dlen = snprintf(data, sizeof(data), "port:0:%d:1", vid);
                call_core(XG_CMD_VLAN_SET, data, dlen, NULL, 0);
                cli_printf(ctx, "\r\nAccess port PVID set to VLAN %d\r\n\r\n", vid);
                cli_write_log(ctx, "switchport access vlan *");
            } else if (strcmp(words[1], "trunk") == 0 && wc >= 5 &&
                       strcmp(words[2], "allowed") == 0 && strcmp(words[3], "vlan") == 0) {
                /* switchport trunk allowed vlan <vid> */
                uint16_t vid = (uint16_t)atoi(words[4]);
                char data[32];
                int dlen = snprintf(data, sizeof(data), "port:0:%d:2", vid);
                call_core(XG_CMD_VLAN_SET, data, dlen, NULL, 0);
                cli_printf(ctx, "\r\nTrunk port allowed VLAN %d\r\n\r\n", vid);
                cli_write_log(ctx, "switchport trunk allowed vlan *");
            } else if (strcmp(words[1], "trunk") == 0 && wc >= 5 &&
                       strcmp(words[2], "native") == 0 && strcmp(words[3], "vlan") == 0) {
                /* switchport trunk native vlan <vid> */
                uint16_t vid = (uint16_t)atoi(words[4]);
                char data[32];
                int dlen = snprintf(data, sizeof(data), "port:0:%d:2", vid);
                call_core(XG_CMD_VLAN_SET, data, dlen, NULL, 0);
                cli_printf(ctx, "\r\nTrunk native VLAN set to %d\r\n\r\n", vid);
                cli_write_log(ctx, "switchport trunk native vlan *");
            } else {
                cli_printf(ctx, "\r\n%% Usage:\r\n");
                cli_printf(ctx, "  switchport mode access|trunk|hybrid\r\n");
                cli_printf(ctx, "  switchport access vlan <vid>\r\n");
                cli_printf(ctx, "  switchport trunk allowed vlan <vid>\r\n");
                cli_printf(ctx, "  switchport trunk native vlan <vid>\r\n\r\n");
            }
        } else if (strcmp(cmd, "privilege") == 0 && wc >= 2 &&
                   strcmp(words[1], "password") == 0) {
            const char *new_pwd = (wc >= 3) ? words[2] : DEFAULT_PRIV_PASSWORD;
            cli_cmd_set_password(ctx, new_pwd);
            cli_write_log(ctx, "privilege password *");
        } else if (strcmp(cmd, "interface") == 0 && wc >= 2 &&
                   strcmp(words[1], "mgmt") == 0) {
            ctx->mode = CLI_MODE_CONFIG_IF;
            strncpy(ctx->if_name, "mgmt0", sizeof(ctx->if_name) - 1);
            ctx->if_name[sizeof(ctx->if_name) - 1] = '\0';
            xg_cli_set_prompt(ctx);
            cli_printf(ctx, "\r\nEntered interface mgmt0 configuration.\r\n");
        } else if (strcmp(cmd, "ip") == 0 && wc >= 3 &&
                   strcmp(words[1], "default-gateway") == 0) {
            char data[256];
            int len = snprintf(data, sizeof(data), "gateway%c%s", '\0', words[2]);
            call_core(XG_CMD_CONFIG_SET, data, len + 1, NULL, 0);
            cli_printf(ctx, "\r\nDefault gateway set to %s\r\n\r\n", words[2]);
            cli_write_log(ctx, cmd_copy);
        } else if (strcmp(cmd, "ip") == 0 && wc >= 4 &&
                   strcmp(words[1], "address") == 0) {
            char data[256];
            int len = snprintf(data, sizeof(data), "ip%c%s %s", '\0', words[2], words[3]);
            call_core(XG_CMD_CONFIG_SET, data, len + 1, NULL, 0);
            cli_printf(ctx, "\r\nIP address set to %s/%s\r\n\r\n", words[2], words[3]);
            cli_write_log(ctx, cmd_copy);
        } else if (strcmp(cmd, "ntp") == 0 && wc >= 3 &&
                   strcmp(words[1], "server") == 0) {
            /* ntp server <address> */
            char data[256];
            int len = snprintf(data, sizeof(data), "ntp%c%s", '\0', words[2]);
            call_core(XG_CMD_CONFIG_SET, data, len + 1, NULL, 0);
            cli_printf(ctx, "\r\nNTP server set to %s\r\n", words[2]);
            cli_printf(ctx, "Use 'ntp sync' to synchronize now.\r\n\r\n");
            cli_write_log(ctx, cmd_copy);
        } else if (strcmp(cmd, "ntp") == 0 && wc >= 2 &&
                   strcmp(words[1], "enable") == 0) {
            cli_printf(ctx, "\r\nNTP enabled\r\n\r\n");
            cli_write_log(ctx, "ntp enable");
        } else if (strcmp(cmd, "no") == 0 && wc >= 3 &&
                   strcmp(words[1], "ntp") == 0 &&
                   strcmp(words[2], "enable") == 0) {
            cli_printf(ctx, "\r\nNTP disabled\r\n\r\n");
            cli_write_log(ctx, "no ntp enable");
        } else if (strcmp(cmd, "clock") == 0 && wc >= 3 &&
                   strcmp(words[1], "timezone") == 0) {
            /* clock timezone <tz> - e.g. Asia/Tokyo, UTC */
            char data[256];
            int len = snprintf(data, sizeof(data), "timezone%c%s", '\0', words[2]);
            call_core(XG_CMD_CONFIG_SET, data, len + 1, NULL, 0);
            cli_printf(ctx, "\r\nTimezone set to %s\r\n", words[2]);
            cli_printf(ctx, "(Effective after next NTP sync or system reboot)\r\n\r\n");
            cli_write_log(ctx, cmd_copy);
        } else if (strcmp(cmd, "service") == 0 && wc >= 2) {
            if (strcmp(words[1], "ssh") == 0) {
                char data[64];
                int dlen = snprintf(data, sizeof(data), "ssh%c1", '\0');
                call_core(XG_CMD_CONFIG_SET, data, dlen + 1, NULL, 0);
                cli_printf(ctx, "\r\nSSH enabled\r\n\r\n");
                cli_write_log(ctx, "service ssh");
            } else if (strcmp(words[1], "telnet") == 0) {
                char data[64];
                int dlen = snprintf(data, sizeof(data), "telnet%c1", '\0');
                call_core(XG_CMD_CONFIG_SET, data, dlen + 1, NULL, 0);
                cli_printf(ctx, "\r\nTelnet enabled\r\n\r\n");
                cli_write_log(ctx, "service telnet");
            }
        } else if (strcmp(cmd, "no") == 0 && wc >= 3 &&
                   strcmp(words[1], "service") == 0) {
            if (strcmp(words[2], "ssh") == 0) {
                char data[64];
                int dlen = snprintf(data, sizeof(data), "ssh%c0", '\0');
                call_core(XG_CMD_CONFIG_SET, data, dlen + 1, NULL, 0);
                cli_printf(ctx, "\r\nSSH disabled\r\n\r\n");
                cli_write_log(ctx, "no service ssh");
            } else if (strcmp(words[2], "telnet") == 0) {
                char data[64];
                int dlen = snprintf(data, sizeof(data), "telnet%c0", '\0');
                call_core(XG_CMD_CONFIG_SET, data, dlen + 1, NULL, 0);
                cli_printf(ctx, "\r\nTelnet disabled\r\n\r\n");
                cli_write_log(ctx, "no service telnet");
            }
        } else if (strcmp(cmd, "no") == 0 && wc >= 2 &&
                   strcmp(words[1], "shutdown") == 0) {
            cli_printf(ctx, "\r\nInterface enabled\r\n\r\n");
            cli_write_log(ctx, "no shutdown");
        } else if (strcmp(cmd, "snmp-agent") == 0 && wc >= 3) {
            if (strcmp(words[1], "community") == 0) {
                char data[128];
                int dlen = snprintf(data, sizeof(data), "snmp_community%c%s", '\0', words[2]);
                call_core(XG_CMD_CONFIG_SET, data, dlen + 1, NULL, 0);
                cli_printf(ctx, "\r\nSNMP community set\r\n\r\n");
                cli_write_log(ctx, "snmp-agent community *");
            } else if (strcmp(words[1], "host") == 0) {
                const char *host = words[2];
                int port = (wc >= 4) ? atoi(words[3]) : 162;
                cli_printf(ctx, "\r\nSNMP trap host %s:%d configured\r\n\r\n", host, port);
                cli_write_log(ctx, "snmp-agent host *");
            } else if (strcmp(words[1], "trap") == 0 || strcmp(words[1], "notify") == 0) {
                if (wc >= 4 && strcmp(words[2], "host") == 0) {
                    const char *host = words[3];
                    int port = 162;
                    if (wc >= 5 && atoi(words[4]) > 0) port = atoi(words[4]);
                    FILE *fp = fopen("/mnt/UDISK/param/snmp_trap.cfg", "w");
                    if (fp) {
                        fprintf(fp, "host=%s\nport=%d\ncommunity=public\nversion=2c\nenabled=1\n", host, port);
                        fclose(fp);
                        cli_printf(ctx, "\r\nSNMP Trap host set to %s:%d\r\n", host, port);
                        cli_write_log(ctx, "snmp-agent trap host *");
                    } else {
                        cli_printf(ctx, "\r\n%% Failed to save Trap config\r\n\r\n");
                    }
                } else {
                    cli_printf(ctx, "\r\n%% Usage: snmp-agent trap host <ip> [port]\r\n\r\n");
                }
            }
        } else if (strcmp(cmd, "no") == 0 && wc >= 2 && strcmp(words[1], "snmp-agent") == 0) {
            FILE *fp = fopen("/mnt/UDISK/param/snmp_trap.cfg", "w");
            if (fp) {
                fprintf(fp, "host=127.0.0.1\nport=162\ncommunity=public\nversion=2c\nenabled=0\n");
                fclose(fp);
                cli_printf(ctx, "\r\nSNMP Trap disabled\r\n\r\n");
            } else {
                cli_printf(ctx, "\r\n%% Failed to save Trap config\r\n\r\n");
            }
        } else if (strcmp(cmd, "help") == 0 || strcmp(cmd, "?") == 0) {
            cli_show_help(ctx);
        } else {
            cli_printf(ctx, "\r\n%% Unknown command: %s\r\n\r\n", words[0]);
        }
        return XG_OK;
    }

    /* ==========================================
     * interface配置子模式 (config-if)
     * ========================================== */
    if (ctx->mode == CLI_MODE_CONFIG_IF) {
        const char *cmd = words[0];

        if (strcmp(cmd, "end") == 0) {
            /* end: 直接退回 privilege 模式 */
            while (ctx->mode > CLI_MODE_PRIV) {
                xg_cli_exit(ctx);
            }
            cli_printf(ctx, "\r\nExited configuration mode.\r\n");
        } else if (strcmp(cmd, "exit") == 0) {
            xg_cli_exit(ctx);
            cli_printf(ctx, "\r\nExited interface configuration.\r\n");
        } else if (strcmp(cmd, "ip") == 0 && wc >= 4 &&
                   strcmp(words[1], "address") == 0) {
            /* ip address <ip> <netmask> */
            char data[256];
            int dlen = snprintf(data, sizeof(data), "ip%c%s", '\0', words[2]);
            call_core(XG_CMD_CONFIG_SET, data, dlen, NULL, 0);
            dlen = snprintf(data, sizeof(data), "netmask%c%s", '\0', words[3]);
            call_core(XG_CMD_CONFIG_SET, data, dlen, NULL, 0);
            cli_printf(ctx, "\r\nIP address set to %s/%s\r\n\r\n", words[2], words[3]);
            cli_write_log(ctx, "ip address */*");
        } else if (strcmp(cmd, "no") == 0 && wc >= 2) {
            if (strcmp(words[1], "shutdown") == 0) {
                /* no shutdown - 启用接口 */
                cli_printf(ctx, "\r\nInterface enabled\r\n\r\n");
                cli_write_log(ctx, "no shutdown");
            } else if (strcmp(words[1], "ip") == 0 && wc >= 4 &&
                       strcmp(words[2], "address") == 0) {
                /* no ip address - 清除IP */
                char data[64];
                int dlen = snprintf(data, sizeof(data), "ip%c", '\0');
                call_core(XG_CMD_CONFIG_SET, data, dlen, NULL, 0);
                cli_printf(ctx, "\r\nIP address removed\r\n\r\n");
                cli_write_log(ctx, "no ip address");
            } else {
                cli_printf(ctx, "\r\n%% Unknown 'no' command\r\n\r\n");
            }
        } else if (strcmp(cmd, "shutdown") == 0) {
            /* shutdown - 禁用接口 */
            cli_printf(ctx, "\r\nInterface disabled\r\n\r\n");
            cli_write_log(ctx, "shutdown");
        } else if (strcmp(cmd, "description") == 0 && wc >= 2) {
            cli_printf(ctx, "\r\nDescription set\r\n\r\n");
            cli_write_log(ctx, "description *");
        } else if (strcmp(cmd, "help") == 0 || strcmp(cmd, "?") == 0) {
            cli_printf(ctx, "\r\n  ip address <A.B.C.D> <M.M.M.M>  Set IP address and netmask\r\n");
            cli_printf(ctx, "  no shutdown                       Enable interface (default)\r\n");
            cli_printf(ctx, "  shutdown                          Disable interface\r\n");
            cli_printf(ctx, "  description <text>                Set interface description\r\n");
            cli_printf(ctx, "  exit, end                        Return to config mode\r\n\r\n");
        } else {
            cli_printf(ctx, "\r\n%% Unknown command: %s\r\n\r\n", words[0]);
        }
        return XG_OK;
    }

    return XG_OK;
}


/* ---- cli/serial/src/xg1x2_cli_serial.c ---- */

/**
 * @file xg1x2_cli_serial.c
 * @brief 串口CLI程序
 *
 * 支持真实串口设备（如 /dev/ttyAS0、/dev/ttyS0）。
 * 用法: xg1x2_cli_serial [device] [baudrate]
 *       默认: /dev/ttyAS0 115200
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <errno.h>
#include <sys/time.h>

#include "xg1x2_cli.h"
#include "../../core/inc/xg1x2_common.h"

#define DEFAULT_SERIAL_DEV   "/dev/ttyAS0"
#define DEFAULT_BAUD         115200

/* 波特率对照表 */
static speed_t parse_baud(int baud)
{
    switch (baud) {
        case 9600:   return B9600;
        case 19200:  return B19200;
        case 38400:  return B38400;
        case 57600:  return B57600;
        case 115200: return B115200;
        case 230400: return B230400;
        case 460800: return B460800;
        case 921600: return B921600;
        default:     return B115200;
    }
}

/*==============================================
 * 串口配置
 *==============================================*/

static int setup_serial(int fd, speed_t baud)
{
    struct termios tty;

    if (tcgetattr(fd, &tty) != 0) {
        return -1;
    }

    /* 原始模式：禁用所有特殊处理 */
    cfmakeraw(&tty);

    /* 波特率 */
    cfsetispeed(&tty, baud);
    cfsetospeed(&tty, baud);

    /* 8N1，使能接收 */
    tty.c_cflag = CS8 | CREAD | CLOCAL | HUPCL;
    tty.c_lflag = 0;  /* 非规范模式 */
    tty.c_iflag = 0;  /* 无输入处理 */
    tty.c_oflag = 0;  /* 无输出处理 */

    tty.c_cc[VMIN] = 1;
    tty.c_cc[VTIME] = 0;

    tcflush(fd, TCIFLUSH);
    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        return -1;
    }

    return 0;
}

/*==============================================
 * 行读取（带回显）
 *==============================================*/

static int read_serial_line(int fd, char *buf, int max_len)
{
    int n = 0;
    char c;

    while (n < max_len - 1) {
        ssize_t r = read(fd, &c, 1);
        if (r <= 0) {
            break;
        }

        /* 换行结束 */
        if (c == '\r' || c == '\n') {
            char next;
            struct timeval tv = {0, 100000};
            fd_set rfds; FD_ZERO(&rfds); FD_SET(fd, &rfds);
            if (select(fd + 1, &rfds, NULL, NULL, &tv) > 0)
                read(fd, &next, 1);
            write(fd, "\r\n", 2);
            break;
        }

        /* 退格 */
        if (c == '\b' && n > 0) {
            write(fd, "\b \b", 3);
            n--;
            continue;
        }
        if ((unsigned char)c == 0x7F && n > 0) {  /* DEL 字符 */
            write(fd, "\b \b", 3);
            n--;
            continue;
        }

        buf[n++] = c;
        write(fd, &c, 1); /* 回显 */
    }

    buf[n] = '\0';
    return n;
}

/*==============================================
 * 主程序
 *==============================================*/

int main(int argc, char *argv[])
{
    const char *dev = DEFAULT_SERIAL_DEV;
    int baud = DEFAULT_BAUD;

    /* 解析命令行参数 */
    if (argc >= 2) {
        dev = argv[1];
    }
    if (argc >= 3) {
        baud = atoi(argv[2]);
        if (baud <= 0) baud = DEFAULT_BAUD;
    }

    printf("Serial CLI: device=%s baud=%d\n", dev, baud);
    printf("Version: %s (build %d)\n", XG1X2_VERSION_STR, XG1X2_VERSION_BUILD);
    printf("Attempting to open %s...\n", dev);

    /* 打开串口 */
    int fd = open(dev, O_RDWR | O_NOCTTY);
    if (fd < 0) {
        fprintf(stderr, "Cannot open %s: %s\n", dev, strerror(errno));
        return 1;
    }
    printf("%s opened successfully.\n", dev);

    /* 串口配置，含多次重试（启动初期设备可能未就绪） */
    speed_t baud_rate = parse_baud(baud);
    int setup_ok = 0;
    for (int retry = 0; retry < 5; retry++) {
        if (setup_serial(fd, baud_rate) == 0) {
            setup_ok = 1;
            break;
        }
        fprintf(stderr, "setup_serial retry %d/5...\n", retry + 1);
        usleep(500000); /* 等待 500ms */
    }

    if (!setup_ok) {
        fprintf(stderr, "Failed to setup %s after 5 retries\n", dev);
        close(fd);
        return 1;
    }
    printf("Serial port configured: %s @ %d baud\n", dev, baud);

    /* 串口CLI上下文 */
    xg_cli_context_t ctx;
    xg_cli_init(&ctx, CLI_TYPE_SERIAL, fd);

    char welcome[256];
    int len = snprintf(welcome, sizeof(welcome),
        "\r\n"
        "XG1X2 Optical Switch CLI\r\n"
        "Version: %s (build %d)\r\n"
        "Device: %s @ %d baud\r\n"
        "\r\n",
        XG1X2_VERSION_STR, XG1X2_VERSION_BUILD, dev, baud);
    write(fd, welcome, len);

    /* 物理接触 = 最高权限，无需登录 */
    strncpy(ctx.cli_user, "root", sizeof(ctx.cli_user) - 1);
    ctx.priv_level = 15;

    write(fd, "Logged in as: root (privilege 15)\r\n", 35);
    write(fd, "WARNING: Serial console has full privilege.\r\n", 47);
    write(fd, "Type 'help' for commands, 'exit' to quit.\r\n\r\n", 42);

    cli_main_loop(&ctx);

    write(fd, "\r\nGoodbye!\r\n", 14);
    xg_cli_deinit(&ctx);
    close(fd);
    return 0;
}


/* ---- cli/net/src/xg1x2_cli_net.c ---- */

/**
 * @file xg1x2_cli_net.c
 * @brief 网络CLI程序 - 支持Telnet模式
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <errno.h>
#include <signal.h>
#include <ctype.h>
#include <sys/select.h>

#include "xg1x2_cli.h"
#include "../../core/inc/xg1x2_common.h"

#define DEFAULT_PORT  23  /* Telnet端口 */

static volatile int g_running = 1;

static void signal_handler(int signo)
{
    (void)signo;
    g_running = 0;
}

/**
 * @brief Telnet协议处理 - 读取一行
 */
static int read_telnet_line(int fd, char *buf, int max_len)
{
    int n = 0;
    char c;

    while (n < max_len - 1) {
        ssize_t r = read(fd, &c, 1);
        if (r <= 0) {
            break;
        }

        /* Telnet IAC 处理 */
        if ((unsigned char)c == 0xFF) {
            char cmd[2];
            if (read(fd, &cmd[0], 1) != 1) break;
            if (read(fd, &cmd[1], 1) != 1) break;
            /* WILL/WONT/DO/DONT -> 正确响应
         * IAC DO ECHO  -> IAC WILL ECHO  (服务器同意处理回显)
         * IAC DONT ECHO -> IAC WONT ECHO  (服务器拒绝处理回显，客户端自行回显)
         * IAC DO LINEMODE -> IAC WONT LINEMODE (拒绝行模式，保持字符模式)
         */
            char resp[3] = {0xFF,
                (cmd[0] == 0xFD) ? (char)0xFB :   /* DO -> WILL  (同意) */
                (cmd[0] == 0xFB) ? (char)0xFD :   /* WILL -> DO (要求客户端也同意) */
                (char)0xFC,                        /* DONT/WONT -> WONT */
                cmd[1]};
            write(fd, resp, 3);
            continue;
        }

        if (c == '\r') {
            /* 尝试读下一个字符 */
            char next;
            struct timeval tv = {0, 100000}; /* 100ms超时 */
            fd_set rfds;
            FD_ZERO(&rfds);
            FD_SET(fd, &rfds);
            if (select(fd + 1, &rfds, NULL, NULL, &tv) > 0) {
                read(fd, &next, 1);
            }
            write(fd, "\r\n", 2);
            break;
        }

        if (c == '\n') {
            write(fd, "\r\n", 2);
            break;
        }

        if (c == '\b' && n > 0) {
            write(fd, " \b", 2);
            n--;
            continue;
        }

        buf[n++] = c;
    }

    buf[n] = '\0';
    return n;
}

/**
 * @brief 处理客户端连接
 */
static void* client_handler(void *arg)
{
    int client_fd = *(int*)arg;
    free(arg);

    xg_cli_context_t ctx;
    xg_cli_init(&ctx, CLI_TYPE_NET, client_fd);

    /* 欢迎信息（不主动发送 Telnet 协商选项，Windows telnet 默认本地回显即可正常工作） */
    char welcome[256];
    snprintf(welcome, sizeof(welcome),
             "\r\nXG1X2 Optical Switch CLI\r\n"
             "Version: %s\r\n"
             "Type 'help' for commands.\r\n\r\n",
             XG1X2_VERSION_STR);
    write(client_fd, welcome, strlen(welcome));

    /* Cisco 风格本地账户登录 */
    if (cli_do_login(&ctx) != 0) {
        xg_cli_deinit(&ctx);
        close(client_fd);
        return NULL;
    }

    /* 调试：登录成功后进入命令循环 */
    printf("[cli_net] DEBUG: Login OK, entering loop (g_running=%d)\n", g_running);
    fflush(stdout);
    fflush(stdout);

 fflush(stdout);
    char line[256];
    while (g_running) {
        /* 写提示符前加调试 */
        fprintf(stderr, "[cli_net] Loop: g_running=%d client_fd=%d\n", g_running, client_fd);
        const char *prompt = xg_cli_get_prompt(&ctx);
        ssize_t w = write(client_fd, prompt, strlen(prompt));
        fprintf(stderr, "[cli_net] Wrote prompt: %d bytes\n", (int)w);

        int len = read_telnet_line(client_fd, line, sizeof(line));
        fprintf(stderr, "[cli_net] Read line: len=%d cmd='%s'\n", len, line);
        if (len <= 0) {
            fprintf(stderr, "[cli_net] Read returned <=0, breaking\n");
            break;
        }

        int ret = xg_cli_exec_cmd(&ctx, line);
        fprintf(stderr, "[cli_net] Exec ret=%d\n", ret);
        if (ret < 0) {
            fprintf(stderr, "[cli_net] ret<0, breaking\n");
            break;
        }
    }

    xg_cli_deinit(&ctx);
    close(client_fd);
    return NULL;
}

/**
 * @brief Shell交互模式
 */
static void shell_mode(void)
{
    xg_cli_context_t ctx;
    xg_cli_init(&ctx, CLI_TYPE_NET, STDOUT_FILENO);

    printf("\r\nXG1X2 Optical Switch CLI\r\n");
    printf("Version: %s\r\n", XG1X2_VERSION_STR);
    printf("Type 'help' for commands. Type 'exit' to quit.\r\n\r\n");

    char line[256];
    while (g_running) {
        printf("%s", xg_cli_get_prompt(&ctx));
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL) {
            break;
        }
        line[strcspn(line, "\r\n")] = '\0';

        int ret = xg_cli_exec_cmd(&ctx, line);
        if (ret < 0) {
            break;
        }
    }

    xg_cli_deinit(&ctx);
}

/**
 * @brief 主函数
 */
/**
 * @brief 从配置文件读取 telnet_enabled 状态
 * @return 1=启用, 0=禁用, -1=读取失败（默认启用）
 *
 * 解析 "telnet_enabled": true/false
 */
static int read_telnet_enabled(void)
{
    FILE *fp = fopen("/mnt/UDISK/param/config.json", "r");
    if (!fp) return -1;  /* 文件不存在，默认启用 */

    char buf[512];
    while (fgets(buf, sizeof(buf), fp)) {
        /* 查找 "telnet_enabled": 这段 */
        char *p = strstr(buf, "\"telnet_enabled\"");
        if (!p) continue;

        /* 跳过 key，找 value */
        p = strchr(p, ':');
        if (!p) continue;
        p++;

        /* 跳过空白和可能的 "true"/"false" 字符串 */
        while (*p == ' ' || *p == '\t') p++;

        if (strncmp(p, "true", 4) == 0 || strncmp(p, "1", 1) == 0) {
            fclose(fp);
            return 1;
        } else if (strncmp(p, "false", 5) == 0 || strncmp(p, "0", 1) == 0) {
            fclose(fp);
            return 0;
        }
    }

    fclose(fp);
    return -1;  /* 未找到，默认启用 */
}

int main(int argc, char *argv[])
{
    int port = DEFAULT_PORT;
    int shell = 0;
    int telnet_disabled = 0;  /* 命令行强制禁用 */

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--shell") == 0) {
            shell = 1;
        } else if (strcmp(argv[i], "--disable-telnet") == 0) {
            telnet_disabled = 1;
        } else if (isdigit(argv[i][0])) {
            port = atoi(argv[i]);
        }
    }

    /* Shell模式：直接与stdin/stdout交互 */
    if (shell || isatty(STDIN_FILENO)) {
        shell_mode();
        return 0;
    }

    /* 检查配置文件：telnet 是否被禁用 */
    if (!telnet_disabled) {
        int cfg = read_telnet_enabled();
        if (cfg == 0) {
            telnet_disabled = 1;
        }
    }

    /* Telnet 被禁用时，不监听 port 23，直接退出 */
    if (telnet_disabled) {
        printf("[cli_net] Telnet is disabled (see 'no service telnet'). Exiting.\n");
        return 0;
    }

    /* 服务器模式：监听Telnet端口 */
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        close(sockfd);
        return 1;
    }

    if (listen(sockfd, 10) < 0) {
        perror("listen");
        close(sockfd);
        return 1;
    }

    printf("Network CLI listening on port %d\n", port);

    while (g_running) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(sockfd, (struct sockaddr*)&client_addr, &client_len);

        if (client_fd < 0) {
            if (errno == EINTR) continue;
            perror("accept");
            break;
        }

        printf("Client connected: %s:%d\n",
               inet_ntoa(client_addr.sin_addr),
               ntohs(client_addr.sin_port));

        int *pclient = malloc(sizeof(int));
        if (!pclient) {
            close(client_fd);
            continue;
        }
        *pclient = client_fd;

        pthread_t tid;
        if (pthread_create(&tid, NULL, client_handler, pclient) != 0) {
            free(pclient);
            close(client_fd);
        } else {
            pthread_detach(tid);
        }
    }

    close(sockfd);
    return 0;
}


/* ---- snmp/src/xg1x2_snmp.c ---- */

/**
 * @file xg1x2_snmp.c
 * @brief XG1X2 SNMP Sub-Agent - 基于 net-snmp 5.8 AgentX 协议
 *
 * 架构:
 *   NMS --> snmpd(主代理:161) --AgentX--> 本程序 --UDS--> xg1x2_core
 *
 * snmpd.conf 需要配置:
 *   master agentx
 *
 * 编译 (x86 本地):
 *   NETSNMP_PREFIX=/usr/local/xg1x2-snmp make ARCH=x86 -C snmp
 *
 * 编译 (ARM 交叉):
 *   NETSNMP_PREFIX=/usr/local/xg1x2-snmp make ARCH=arm CROSS_PREFIX=arm-linux-gnueabihf- -C snmp
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <time.h>
#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

/* net-snmp: MUST include config first */
#include <net-snmp/net-snmp-config.h>
#include <net-snmp/net-snmp-includes.h>
#include <net-snmp/agent/net-snmp-agent-includes.h>
#include <net-snmp/agent/snmpd.h>   /* SUB_AGENT, MASTER_AGENT */
#include <net-snmp/agent/mib_modules.h>  /* init_mib_modules */

#include "../core/inc/xg1x2_common.h"
#include "../lib/xg1x2_uds.h"

/*==============================================
 * OID 定义（与 XG1X2-MIB.mib 对应）
 * 1.3.6.1.4.1.60401.1.100.{group}.{item}
 *==============================================*/

#define OID_LEN  12  /* 基础 OID 长度 */

static oid oid_device_status[]   = { 1,3,6,1,4,1,60401,1,100,1,1,1 };
static oid oid_switch_port[]      = { 1,3,6,1,4,1,60401,1,100,1,1,2 };
static oid oid_switch_count[]     = { 1,3,6,1,4,1,60401,1,100,1,1,3 };
static oid oid_device_model[]     = { 1,3,6,1,4,1,60401,1,100,1,1,4 };
static oid oid_device_serial[]    = { 1,3,6,1,4,1,60401,1,100,1,1,5 };
static oid oid_sw_version[]       = { 1,3,6,1,4,1,60401,1,100,1,1,6 };
static oid oid_uptime[]           = { 1,3,6,1,4,1,60401,1,100,1,1,7 };

/*==============================================
 * 设备状态缓存
 *==============================================*/
static struct {
    int         current_port;
    int         switch_count;
    char        model[32];
    char        serial[32];
    char        sw_version[16];
    float       cpu_usage;
    float       mem_total;
    float       mem_free;
    int         power_status;
    uint64_t   uptime;
    time_t      last_refresh;
} g_dev = {
    .current_port = 1,
    .model = XG1X2_DEVICE_MODEL,
    .serial = "XG1X2-DEFAULT-001",
    .sw_version = XG1X2_VERSION_STR,
};

/*==============================================
 * UDS 通信：查询/控制 xg1x2_core
 *==============================================*/

static void update_dev_state(void)
{
    /* 每秒最多刷新一次 */
    if (time(NULL) - g_dev.last_refresh < 1) return;

    xg_uds_client_t *c = xg_uds_client_create(XG1X2_CORE_SOCK);
    if (!c) return;

    if (xg_uds_client_connect(c) != XG_OK) {
        xg_uds_client_destroy(c);
        return;
    }

    uint8_t buf[256];
    uint32_t len;

    /* 获取光路状态 */
    len = sizeof(buf);
    if (xg_uds_client_call(c, XG_CMD_SWITCH_GET, NULL, 0, buf, &len, 3000) == XG_OK) {
        if (len >= 4) g_dev.current_port = (int)buf[0];
    }

    /* 获取系统状态 */
    len = sizeof(buf);
    if (xg_uds_client_call(c, XG_CMD_SYS_STATUS, NULL, 0, buf, &len, 3000) == XG_OK) {
        if (len >= sizeof(xg_sys_status_t)) {
            xg_sys_status_t *s = (xg_sys_status_t*)buf;
            g_dev.cpu_usage  = s->cpu_usage;
            g_dev.mem_total  = s->mem_total;
            g_dev.mem_free   = s->mem_free;
            g_dev.power_status = s->power_status;
            g_dev.uptime     = s->uptime;
        }
    }

    /* 获取设备信息 */
    len = sizeof(buf);
    if (xg_uds_client_call(c, XG_CMD_DEV_INFO, NULL, 0, buf, &len, 3000) == XG_OK) {
        if (len >= sizeof(xg_device_info_t)) {
            xg_device_info_t *i = (xg_device_info_t*)buf;
            if (i->model[0])     strncpy(g_dev.model, i->model, sizeof(g_dev.model)-1);
            if (i->serial[0])   strncpy(g_dev.serial, i->serial, sizeof(g_dev.serial)-1);
            if (i->sw_version[0]) strncpy(g_dev.sw_version, i->sw_version, sizeof(g_dev.sw_version)-1);
        }
    }

    xg_uds_client_destroy(c);
    g_dev.last_refresh = time(NULL);
}

static int do_switch_set(int port)
{
    if (port != 1 && port != 2) return -1;

    xg_uds_client_t *c = xg_uds_client_create(XG1X2_CORE_SOCK);
    if (!c) return -1;

    int ret = -1;
    if (xg_uds_client_connect(c) == XG_OK) {
        uint8_t p = (uint8_t)port;
        uint8_t rbuf[64];
        uint32_t rlen = sizeof(rbuf);
        if (xg_uds_client_call(c, XG_CMD_SWITCH_SET, &p, 1, rbuf, &rlen, 3000) == XG_OK) {
            g_dev.current_port = port;
            g_dev.switch_count++;
            ret = 0;
        }
    }
    xg_uds_client_destroy(c);
    return ret;
}

/*==============================================
 * 辅助宏
 *==============================================*/

#define GET_VAL(o)  (reqinfo->mode == MODE_GET || reqinfo->mode == MODE_GETNEXT)
#define SET_VAL(o)  (reqinfo->mode == MODE_SET_ACTION)

/*==============================================
 * SNMP Handler: xg1x2DeviceStatus (RO)
 * 1=OK, 2=WARNING, 3=ERROR
 *==============================================*/
static int handle_device_status(netsnmp_mib_handler *h,
                               netsnmp_handler_registration *reg,
                               netsnmp_agent_request_info *reqinfo,
                               netsnmp_request_info *requests)
{
    (void)h; (void)reg;
    static int val = 1;

    if (GET_VAL(reqinfo)) {
        update_dev_state();
        val = (g_dev.power_status == 1) ? 1 : 3;
        snmp_set_var_typed_value(requests->requestvb, ASN_INTEGER, &val, sizeof(val));
        if (reqinfo->mode == MODE_GETNEXT) {
            snmp_set_var_objid(requests->requestvb, oid_switch_port, OID_LEN);
        }
    }
    return SNMP_ERR_NOERROR;
}

/*==============================================
 * SNMP Handler: xg1x2SwitchPort (RW)
 *==============================================*/
static int handle_switch_port(netsnmp_mib_handler *h,
                              netsnmp_handler_registration *reg,
                              netsnmp_agent_request_info *reqinfo,
                              netsnmp_request_info *requests)
{
    (void)h; (void)reg;

    if (GET_VAL(reqinfo)) {
        update_dev_state();
        snmp_set_var_typed_value(requests->requestvb, ASN_INTEGER,
            &g_dev.current_port, sizeof(g_dev.current_port));
        if (reqinfo->mode == MODE_GETNEXT) {
            snmp_set_var_objid(requests->requestvb, oid_switch_count, OID_LEN);
        }
        return SNMP_ERR_NOERROR;
    }

    if (reqinfo->mode == MODE_SET_RESERVE1) {
        if (requests->requestvb->type != ASN_INTEGER) {
            return SNMP_ERR_WRONGTYPE;
        }
        return SNMP_ERR_NOERROR;
    }

    if (reqinfo->mode == MODE_SET_ACTION) {
        int port = *(requests->requestvb->val.integer);
        if (port != 1 && port != 2) return SNMP_ERR_WRONGVALUE;
        if (do_switch_set(port) != 0) return SNMP_ERR_GENERR;
        return SNMP_ERR_NOERROR;
    }

    return SNMP_ERR_NOSUCHNAME;
}

/*==============================================
 * SNMP Handler: xg1x2SwitchCount (RO)
 *==============================================*/
static int handle_switch_count(netsnmp_mib_handler *h,
                              netsnmp_handler_registration *reg,
                              netsnmp_agent_request_info *reqinfo,
                              netsnmp_request_info *requests)
{
    (void)h; (void)reg;

    if (GET_VAL(reqinfo)) {
        update_dev_state();
        snmp_set_var_typed_value(requests->requestvb, ASN_COUNTER,
            &g_dev.switch_count, sizeof(g_dev.switch_count));
        if (reqinfo->mode == MODE_GETNEXT) {
            snmp_set_var_objid(requests->requestvb, oid_device_model, OID_LEN);
        }
    }
    return SNMP_ERR_NOERROR;
}

/*==============================================
 * SNMP Handler: xg1x2DeviceModel (RO)
 *==============================================*/
static int handle_device_model(netsnmp_mib_handler *h,
                              netsnmp_handler_registration *reg,
                              netsnmp_agent_request_info *reqinfo,
                              netsnmp_request_info *requests)
{
    (void)h; (void)reg;

    if (GET_VAL(reqinfo)) {
        update_dev_state();
        snmp_set_var_typed_value(requests->requestvb, ASN_OCTET_STR,
            g_dev.model, strlen(g_dev.model));
        if (reqinfo->mode == MODE_GETNEXT) {
            snmp_set_var_objid(requests->requestvb, oid_device_serial, OID_LEN);
        }
    }
    return SNMP_ERR_NOERROR;
}

/*==============================================
 * SNMP Handler: xg1x2DeviceSerial (RO)
 *==============================================*/
static int handle_device_serial(netsnmp_mib_handler *h,
                               netsnmp_handler_registration *reg,
                               netsnmp_agent_request_info *reqinfo,
                               netsnmp_request_info *requests)
{
    (void)h; (void)reg;

    if (GET_VAL(reqinfo)) {
        update_dev_state();
        snmp_set_var_typed_value(requests->requestvb, ASN_OCTET_STR,
            g_dev.serial, strlen(g_dev.serial));
        if (reqinfo->mode == MODE_GETNEXT) {
            snmp_set_var_objid(requests->requestvb, oid_sw_version, OID_LEN);
        }
    }
    return SNMP_ERR_NOERROR;
}

/*==============================================
 * SNMP Handler: xg1x2SoftwareVersion (RO)
 *==============================================*/
static int handle_sw_version(netsnmp_mib_handler *h,
                            netsnmp_handler_registration *reg,
                            netsnmp_agent_request_info *reqinfo,
                            netsnmp_request_info *requests)
{
    (void)h; (void)reg;

    if (GET_VAL(reqinfo)) {
        update_dev_state();
        snmp_set_var_typed_value(requests->requestvb, ASN_OCTET_STR,
            g_dev.sw_version, strlen(g_dev.sw_version));
        if (reqinfo->mode == MODE_GETNEXT) {
            snmp_set_var_objid(requests->requestvb, oid_uptime, OID_LEN);
        }
    }
    return SNMP_ERR_NOERROR;
}

/*==============================================
 * SNMP Handler: xg1x2Uptime (RO, timeticks)
 *==============================================*/
static int handle_uptime(netsnmp_mib_handler *h,
                         netsnmp_handler_registration *reg,
                         netsnmp_agent_request_info *reqinfo,
                         netsnmp_request_info *requests)
{
    (void)h; (void)reg;

    if (GET_VAL(reqinfo)) {
        update_dev_state();
        uint32_t ticks = (uint32_t)(g_dev.uptime * 100);
        snmp_set_var_typed_value(requests->requestvb, ASN_TIMETICKS, &ticks, sizeof(ticks));
        if (reqinfo->mode == MODE_GETNEXT) {
            snmp_set_var_objid(requests->requestvb, oid_uptime, OID_LEN);
        }
    }
    return SNMP_ERR_NOERROR;
}

/*==============================================
 * 信号处理
 *==============================================*/
static volatile int g_running = 1;
static void sig_handler(int sig)
{
    (void)sig;
    g_running = 0;
}

/*==============================================
 * 主函数
 *==============================================*/

int main(int argc, char *argv[])
{
    (void)argc; (void)argv;

    printf("===========================================\n");
    printf("  XG1X2 SNMP Sub-Agent (AgentX)\n");
    printf("  Version: %s\n", XG1X2_VERSION_STR);
    printf("  Net-SNMP: 5.8\n");
    printf("===========================================\n\n");

    /* 信号 */
    signal(SIGTERM, sig_handler);
    signal(SIGINT,  sig_handler);

    /* 禁止 net-snmp 自动加载标准 MIB 模块
     * 子代理只提供自定义 OID，不需要系统 MIB */
    setenv("MIBS", "", 1);

    /* 关键：设置 Agent 角色为 SUB_AGENT
     * 这样 init_agent() 会在内部提前返回，不初始化主代理模块 */
    netsnmp_ds_set_boolean(NETSNMP_DS_APPLICATION_ID,
                            NETSNMP_DS_AGENT_ROLE, SUB_AGENT);
    printf("[SNMP] Agent role: SUB_AGENT\n");

    /* 网络初始化 */
    SOCK_STARTUP;

    /* 初始化 Agent（注册配置处理）
     * 由于已设置 SUB_AGENT 角色，init_agent 会在
     * USING_AGENTX_SUBAGENT_MODULE 分支提前 return */
    printf("[SNMP] init_agent(\"xg1x2_snmp\")...\n");
    init_agent("xg1x2_snmp");
    printf("[SNMP] init_agent done.\n");

    /* 注册 MIB handlers（每个对象单独注册） */
    printf("[SNMP] Registering XG1X2-MIB handlers...\n");
    netsnmp_handler_registration *r;

    r = netsnmp_create_handler_registration(
        "xg1x2DeviceStatus", handle_device_status,
        oid_device_status, OID_LEN, HANDLER_CAN_RONLY);
    if (r && netsnmp_register_handler(r) == SNMPERR_SUCCESS)
        printf("[SNMP]   OK: xg1x2DeviceStatus\n");
    else fprintf(stderr, "[SNMP]   FAIL: xg1x2DeviceStatus\n");

    r = netsnmp_create_handler_registration(
        "xg1x2SwitchPort", handle_switch_port,
        oid_switch_port, OID_LEN, HANDLER_CAN_RWRITE);
    if (r && netsnmp_register_handler(r) == SNMPERR_SUCCESS)
        printf("[SNMP]   OK: xg1x2SwitchPort [RW]\n");
    else fprintf(stderr, "[SNMP]   FAIL: xg1x2SwitchPort\n");

    r = netsnmp_create_handler_registration(
        "xg1x2SwitchCount", handle_switch_count,
        oid_switch_count, OID_LEN, HANDLER_CAN_RONLY);
    if (r && netsnmp_register_handler(r) == SNMPERR_SUCCESS)
        printf("[SNMP]   OK: xg1x2SwitchCount\n");
    else fprintf(stderr, "[SNMP]   FAIL: xg1x2SwitchCount\n");

    r = netsnmp_create_handler_registration(
        "xg1x2DeviceModel", handle_device_model,
        oid_device_model, OID_LEN, HANDLER_CAN_RONLY);
    if (r && netsnmp_register_handler(r) == SNMPERR_SUCCESS)
        printf("[SNMP]   OK: xg1x2DeviceModel\n");
    else fprintf(stderr, "[SNMP]   FAIL: xg1x2DeviceModel\n");

    r = netsnmp_create_handler_registration(
        "xg1x2DeviceSerial", handle_device_serial,
        oid_device_serial, OID_LEN, HANDLER_CAN_RONLY);
    if (r && netsnmp_register_handler(r) == SNMPERR_SUCCESS)
        printf("[SNMP]   OK: xg1x2DeviceSerial\n");
    else fprintf(stderr, "[SNMP]   FAIL: xg1x2DeviceSerial\n");

    r = netsnmp_create_handler_registration(
        "xg1x2SoftwareVersion", handle_sw_version,
        oid_sw_version, OID_LEN, HANDLER_CAN_RONLY);
    if (r && netsnmp_register_handler(r) == SNMPERR_SUCCESS)
        printf("[SNMP]   OK: xg1x2SoftwareVersion\n");
    else fprintf(stderr, "[SNMP]   FAIL: xg1x2SoftwareVersion\n");

    r = netsnmp_create_handler_registration(
        "xg1x2Uptime", handle_uptime,
        oid_uptime, OID_LEN, HANDLER_CAN_RONLY);
    if (r && netsnmp_register_handler(r) == SNMPERR_SUCCESS)
        printf("[SNMP]   OK: xg1x2Uptime\n");
    else fprintf(stderr, "[SNMP]   FAIL: xg1x2Uptime\n");

    /* 初始化 SNMP 库（启动 AgentX 子代理连接） */
    /* 初始化 MIB 模块（snmpd 源码里的关键步骤） */
    printf("[SNMP] init_mib_modules()...\n");
    init_mib_modules();

    /* 初始化 SNMP 库 */
    printf("[SNMP] init_snmp(\"xg1x2_snmp\")...\n");
    init_snmp("xg1x2_snmp");
    printf("[SNMP] init_snmp done.\n");

    /* 启动 AgentX 子代理连接（snmpd 里的 init_master_agent 调用） */
    printf("[SNMP] init_master_agent()...\n");
    int r = init_master_agent();
    if (r != 0) {
        fprintf(stderr, "[SNMP] init_master_agent failed (ret=%d)\n", r);
    } else {
        printf("[SNMP] init_master_agent done.\n");
    }

    printf("\n[SNMP] Registered OIDs:\n");
    printf("       1.3.6.1.4.1.60401.1.100.1.1.1 - xg1x2DeviceStatus    [RO]\n");
    printf("       1.3.6.1.4.1.60401.1.100.1.1.2 - xg1x2SwitchPort     [RW]\n");
    printf("       1.3.6.1.4.1.60401.1.100.1.1.3 - xg1x2SwitchCount     [RO]\n");
    printf("       1.3.6.1.4.1.60401.1.100.1.1.4 - xg1x2DeviceModel      [RO]\n");
    printf("       1.3.6.1.4.1.60401.1.100.1.1.5 - xg1x2DeviceSerial    [RO]\n");
    printf("       1.3.6.1.4.1.60401.1.100.1.1.6 - xg1x2SoftwareVersion [RO]\n");
    printf("       1.3.6.1.4.1.60401.1.100.1.1.7 - xg1x2Uptime          [RO]\n");
    printf("\n[SNMP] Waiting for SNMP requests (AgentX)...\n");

    /* 主事件循环 */
    while (g_running) {
        int fds;
        fd_set fdset;
        struct timeval tv = { 1, 0 };  /* 1秒超时 */

        FD_ZERO(&fdset);
        snmp_select_info(&fds, &fdset, &tv, NULL);
        fds = select(fds, &fdset, NULL, NULL, &tv);

        if (fds > 0) {
            snmp_read(&fdset);
        } else if (fds < 0 && errno == EINTR) {
            continue;
        } else if (fds == 0) {
            /* 超时：处理定时任务（AgentX 重连等） */
            snmp_timeout();
        }
    }

    printf("[SNMP] Shutting down...\n");
    snmp_shutdown("xg1x2_snmp");
    shutdown_agent();
    SOCK_CLEANUP;
    printf("[SNMP] Done.\n");
    return 0;
}


/* ---- upgrade/src/xg1x2_upgrade.c ---- */

/**
 * @file xg1x2_upgrade.c
 * @brief XG1X2 升级模块实现
 *
 * 分工：
 *   - 下载（do_download）：我们实现（SCP/TFTP）
 *   - 验证（do_verify）：同事实现，通过回调注入
 *   - 执行（do_apply）：同事实现，通过回调注入
 *   - 重启（reboot）：我们实现
 */

#define _POSIX_C_SOURCE 199309L
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/sysinfo.h>
#include <errno.h>
#include <stdarg.h>
#include <sys/reboot.h>
#include <linux/reboot.h>
#include <sys/wait.h>

#include "../inc/xg1x2_upgrade.h"
#include "../../core/inc/xg1x2_common.h"
#include "../../core/inc/xg1x2_path.h"

/* ============================================
 * 全局变量前向声明（定义在下面）
 * ============================================ */
static xg_upgrade_status_t  g_upg_status;
static pthread_mutex_t       g_upg_mutex = PTHREAD_MUTEX_INITIALIZER;
static volatile int          g_upg_cancelled = 0;
static xg_upg_progress_cb   g_progress_cb = NULL;

/* ============================================
 * 进度更新
 * ============================================ */
static int update_progress(int percent)
{
    pthread_mutex_lock(&g_upg_mutex);
    g_upg_status.progress = percent;
    pthread_mutex_unlock(&g_upg_mutex);
    if (g_progress_cb) {
        g_progress_cb(percent);
    }
    return XG_OK;
}

/* ============================================
 * 带超时的命令执行
 * 使用 timeout 命令包装 popen，超时时强制终止子进程
 * @return 退出码，-1=超时，-2=启动失败，127=命令不存在
 * ============================================ */
static int run_cmd_with_timeout(const char *cmd, int timeout_sec)
{
    char full_cmd[640];
    snprintf(full_cmd, sizeof(full_cmd),
             "timeout %d sh -c '%s' 2>&1",
             timeout_sec, cmd);

    FILE *fp = popen(full_cmd, "r");
    if (!fp) {
        printf("[Upgrade-CMD] popen failed: %s\n", strerror(errno));
        return -2;
    }

    char line[256];
    int exit_code = -2;
    time_t start = time(NULL);

    /* 循环读输出，每秒检查一次超时 */
    while (1) {
        struct timeval tv;
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(fileno(fp), &rfds);
        tv.tv_sec = 1;
        tv.tv_usec = 0;

        int sel = select(fileno(fp) + 1, &rfds, NULL, NULL, &tv);
        if (sel > 0 && FD_ISSET(fileno(fp), &rfds)) {
            while (fgets(line, sizeof(line), fp)) {
                printf("[Upgrade-CMD] %s", line);
            }
            if (feof(fp)) {
                int status = pclose(fp);
                exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
                break;
            }
        }

        if (time(NULL) - start >= timeout_sec) {
            printf("[Upgrade-CMD] Command timed out after %ds\n", timeout_sec);
            pclose(fp);
            exit_code = -1;
            break;
        }
    }

    if (exit_code == 124) return -1;  /* timeout 命令自己超时 */
    return exit_code;
}
#define XG_UPG_BASE_DIR      XG_UDISK_ROOT "/upgrade"
#define XG_UPG_PKG_DIR       XG_UPG_BASE_DIR "/pkg"
#define XG_UPG_TMP_DIR       XG_UPG_BASE_DIR "/tmp"

/* 默认升级包文件 */
#define XG_UPG_PKG_DEFAULT   XG_UPG_PKG_DIR "/upgrade.bin"

/* ============================================
 * 全局状态
 * ============================================ */
/* g_upg_status, g_upg_mutex, g_upg_cancelled, g_progress_cb 在文件开头已声明 */
static volatile int          g_upg_initialized = 0;
static xg_upg_verify_fn     g_verify_fn       = NULL;
static xg_upg_apply_fn      g_apply_fn        = NULL;
static char                 g_last_local_name[64] = {0};

/* ============================================
 * 内部函数声明
 * ============================================ */
static int ensure_dirs(void);
static int do_download(const char *url, const char *local_name);
static int do_verify(const char *pkg_path,
                    xg_upg_hash_type_t hash_type,
                    const char *expected);
static int do_apply(const char *pkg_path);
static int set_boot_partition(const char *partition);
static int get_partition_from_env(char *active, char *standby, int len);
static int write_uboot_env(const char *key, const char *value);
static int read_uboot_env(const char *key, char *buf, int buflen);
static int check_upgrade_boot_status(void);

/* ============================================
 * 错误码描述
 * ============================================ */
static const char* g_err_strings[] = {
    "OK",
    "General error",
    "Invalid parameter",
    "Download failed",
    "Verify failed",
    "Apply failed",
    "Rollback failed",
    "Upgrade in progress",
    "No package found",
    "Authentication failed",
    "Operation cancelled",
};

const char* xg1x2_upgrade_strerror(int err_code)
{
    int idx = -err_code;
    if (idx < 0 || idx >= (int)(sizeof(g_err_strings)/sizeof(g_err_strings[0]))) {
        return "Unknown error";
    }
    return g_err_strings[idx] ? g_err_strings[idx] : "Unknown error";
}

/* ============================================
 * 同事回调注册
 * ============================================ */
void xg1x2_upgrade_set_verify_callback(xg_upg_verify_fn fn)
{
    g_verify_fn = fn;
    printf("[Upgrade] Verify callback registered\n");
}

void xg1x2_upgrade_set_apply_callback(xg_upg_apply_fn fn)
{
    g_apply_fn = fn;
    printf("[Upgrade] Apply callback registered\n");
}

void xg1x2_upgrade_set_pkg_info(const xg_upgrade_pkg_info_t *info)
{
    if (!info) return;
    pthread_mutex_lock(&g_upg_mutex);
    memcpy(&g_upg_status.pkg_info, info, sizeof(xg_upgrade_pkg_info_t));
    pthread_mutex_unlock(&g_upg_mutex);
    printf("[Upgrade] Package info updated: version=%s, build=%s\n",
           info->version, info->build_date);
}

/* ============================================
 * 模块初始化
 * ============================================ */
int xg1x2_upgrade_init(void)
{
    pthread_mutex_lock(&g_upg_mutex);

    if (g_upg_initialized) {
        pthread_mutex_unlock(&g_upg_mutex);
        return XG_UPG_OK;
    }

    ensure_dirs();

    memset(&g_upg_status, 0, sizeof(g_upg_status));
    g_upg_status.state = XG_UPG_STATE_IDLE;
    g_upg_status.progress = 0;
    get_partition_from_env(g_upg_status.current_partition,
                           g_upg_status.standby_partition,
                           sizeof(g_upg_status.current_partition));

    g_upg_initialized = 1;
    pthread_mutex_unlock(&g_upg_mutex);

    printf("[Upgrade] Module initialized\n");
    printf("[Upgrade] Active partition:   %s\n", g_upg_status.current_partition);
    printf("[Upgrade] Standby partition:  %s\n", g_upg_status.standby_partition);

    /* 检查是否是升级后重启，并确认升级状态 */
    check_upgrade_boot_status();

    return XG_UPG_OK;
}

void xg1x2_upgrade_exit(void)
{
    pthread_mutex_lock(&g_upg_mutex);
    g_upg_initialized = 0;
    pthread_mutex_unlock(&g_upg_mutex);
    printf("[Upgrade] Module exited\n");
}

/* ============================================
 * 目录初始化
 * ============================================ */
static int ensure_dirs(void)
{
    mkdir(XG_UPG_BASE_DIR, 0755);
    mkdir(XG_UPG_PKG_DIR, 0755);
    mkdir(XG_UPG_TMP_DIR, 0755);
    return XG_OK;
}

/* ============================================
 * 从环境变量读取分区信息
 * ============================================ */
static int get_partition_from_env(char *active, char *standby, int len)
{
    char line[256];
    FILE *fp;

    if (active) active[0] = '\0';
    if (standby) standby[0] = '\0';

    /* 默认值 */
    if (active)  strncpy(active,  "rootfs_a", len > 8 ? 8 : len);
    if (standby) strncpy(standby, "rootfs_b", len > 8 ? 8 : len);

    /* 从 /proc/cmdline 解析 boot_partition= */
    fp = fopen("/proc/cmdline", "r");
    if (fp) {
        if (fgets(line, sizeof(line), fp)) {
            char *p = strstr(line, "boot_partition=");
            if (!p) p = strstr(line, "mtdroot=");
            if (p) {
                p = strchr(p, '=');
                if (p) {
                    p++;
                    char *end = p;
                    while (*end && *end != ' ' && *end != '\n') end++;
                    int plen = end - p;
                    if (active && plen > 0 && plen < len) {
                        strncpy(active, p, plen);
                        active[plen] = '\0';
                    }
                }
            }
        }
        fclose(fp);
    }

    /* 备用分区 = 当前分区取反 */
    if (standby && active) {
        if (strstr(active, "rootfs_a")) {
            strncpy(standby, "rootfs_b", len - 1);
        } else {
            strncpy(standby, "rootfs_a", len - 1);
        }
    }
    return XG_OK;
}

/* ============================================
 * 解析 URL，获取 host/path/user/pass
 * ============================================ */
static int parse_url(const char *url, char *proto, int proto_len,
                     char *host, int host_len,
                     char *port_str, int port_len,
                     char *path, int path_len,
                     char *user, int user_len,
                     char *pass, int pass_len)
{
    if (!url || !proto) return -1;

    const char *p = url;
    const char *slash;

    /* 协议 */
    const char *colon = strstr(p, "://");
    if (colon) {
        int plen = colon - p;
        if (plen >= proto_len) plen = proto_len - 1;
        strncpy(proto, p, plen);
        proto[plen] = '\0';
        p = colon + 3;
    } else {
        strncpy(proto, "file", proto_len - 1);
    }

    /* 用户名:密码@ */
    char *at = strchr(p, '@');
    if (at) {
        char *colon2 = strchr(p, ':');
        if (colon2 && colon2 < at) {
            int ulen = colon2 - p;
            int plen2 = at - (colon2 + 1);
            if (ulen >= user_len) ulen = user_len - 1;
            if (plen2 >= pass_len) plen2 = pass_len - 1;
            strncpy(user, p, ulen);
            user[ulen] = '\0';
            strncpy(pass, colon2 + 1, plen2);
            pass[plen2] = '\0';
        } else {
            int ulen = at - p;
            if (ulen >= user_len) ulen = user_len - 1;
            strncpy(user, p, ulen);
            user[ulen] = '\0';
        }
        p = at + 1;
    }

    /* host:port/path */
    slash = strchr(p, '/');
    char *colon3 = strchr(p, ':');

    if (slash && colon3 && colon3 > slash) {
        colon3 = NULL;
    }

    if (colon3) {
        int hlen = colon3 - p;
        if (hlen >= host_len) hlen = host_len - 1;
        strncpy(host, p, hlen);
        host[hlen] = '\0';
        p = colon3 + 1;
        if (slash) {
            int slen = slash - p;
            if (slen >= port_len) slen = port_len - 1;
            strncpy(port_str, p, slen);
            port_str[slen] = '\0';
        }
        if (slash) p = slash;
    } else {
        if (slash) {
            int hlen = slash - p;
            if (hlen >= host_len) hlen = host_len - 1;
            strncpy(host, p, hlen);
            host[hlen] = '\0';
            p = slash;
        } else {
            strncpy(host, p, host_len - 1);
        }
    }

    if (path_len > 0 && p) {
        strncpy(path, p, path_len - 1);
        path[path_len - 1] = '\0';
    }

    return 0;
}

/* ============================================
 * 执行 TFTP 下载
 * ============================================ */
static int do_tftp_download(const char *host, const char *remote_file,
                            const char *local_path)
{
    char cmd[512];
    int ret;

    printf("[Upgrade-TFTP] Downloading %s from %s -> %s\n",
           remote_file, host, local_path);

    /* TFTP 下载：支持二进制模式 */
    snprintf(cmd, sizeof(cmd),
             "tftp -g -r '%s' -l '%s' -p '%s'",
             remote_file, local_path, host);

    printf("[Upgrade-TFTP] CMD: %s\n", cmd);
    ret = run_cmd_with_timeout(cmd, 60);

    if (ret != 0) {
        printf("[Upgrade-TFTP] Download failed (exit=%d)\n", ret);
        return XG_UPG_ERR_DOWNLOAD;
    }

    if (access(local_path, R_OK) != 0) {
        printf("[Upgrade-TFTP] File not found after download: %s\n", local_path);
        return XG_UPG_ERR_DOWNLOAD;
    }

    printf("[Upgrade-TFTP] Download complete: %s\n", local_path);
    return XG_UPG_OK;
}

/* ============================================
 * 执行 SCP 下载
 * ============================================ */
static int do_scp_download(const char *host, const char *remote_path,
                           const char *user, const char *pass,
                           const char *local_path)
{
    char cmd[640];
    int ret;

    printf("[Upgrade-SCP] Downloading %s@%s:%s -> %s\n",
           user, host, remote_path, local_path);

    if (pass && pass[0]) {
        /* 有密码：使用 sshpass + scp */
        snprintf(cmd, sizeof(cmd),
                 "sshpass -p '%s' scp -o StrictHostKeyChecking=no "
                 "-o ConnectTimeout=60 -o BatchMode=no "
                 "'%s@%s:%s' '%s'",
                 pass, user, host, remote_path, local_path);
    } else {
        /* 无密码：使用 scp 直连（需要预置 SSH key）*/
        snprintf(cmd, sizeof(cmd),
                 "scp -o StrictHostKeyChecking=no "
                 "-o ConnectTimeout=60 -o BatchMode=yes "
                 "'%s@%s:%s' '%s'",
                 user, host, remote_path, local_path);
    }

    printf("[Upgrade-SCP] CMD: scp ...\n");  /* 不打印密码 */
    ret = run_cmd_with_timeout(cmd, 120);

    if (ret != 0) {
        printf("[Upgrade-SCP] Download failed (exit=%d)\n", ret);
        if (ret == 1) return XG_UPG_ERR_AUTH;
        return XG_UPG_ERR_DOWNLOAD;
    }

    if (access(local_path, R_OK) != 0) {
        printf("[Upgrade-SCP] File not found after download: %s\n", local_path);
        return XG_UPG_ERR_DOWNLOAD;
    }

    printf("[Upgrade-SCP] Download complete: %s\n", local_path);
    return XG_UPG_OK;
}

/* ============================================
 * 下载主函数（我们实现）
 *
 * URL 格式：
 *   tftp://<host>/<remote_path>
 *   scp://[<user>[:<pass>]@]<host>:/<remote_path>
 * ============================================ */
static int do_download(const char *url, const char *local_name)
{
    char proto[16] = {0};
    char host[128] = {0};
    char port_str[16] = {0};
    char path[256] = {0};
    char user[64] = {0};
    char pass[64] = {0};
    char local_path[320];

    parse_url(url, proto, sizeof(proto),
              host, sizeof(host),
              port_str, sizeof(port_str),
              path, sizeof(path),
              user, sizeof(user),
              pass, sizeof(pass));

    printf("[Upgrade] Download: proto=%s host=%s path=%s user=%s\n",
           proto, host, path, user);

    if (!host[0] || !path[0]) {
        printf("[Upgrade] Invalid URL: %s\n", url);
        return XG_UPG_ERR_PARAM;
    }

    /* 构建本地文件路径 */
    if (local_name && local_name[0]) {
        snprintf(local_path, sizeof(local_path), "%s/%s",
                 XG_UPG_PKG_DIR, local_name);
        strncpy(g_last_local_name, local_name, sizeof(g_last_local_name) - 1);
    } else {
        /* 从 URL path 提取文件名 */
        const char *fname = strrchr(path, '/');
        fname = fname ? fname + 1 : path;
        snprintf(local_path, sizeof(local_path), "%s/%s",
                 XG_UPG_PKG_DIR, fname);
        strncpy(g_last_local_name, fname, sizeof(g_last_local_name) - 1);
    }

    printf("[Upgrade] Local path: %s\n", local_path);

    /* 逐进报告进度（模拟下载过程） */
    for (int i = 0; i <= 80; i += 10) {
        if (g_upg_cancelled) return XG_UPG_ERR_CANCELLED;
        update_progress(i);
        usleep(200000);
    }

    int ret;
    if (strcmp(proto, "scp") == 0) {
        if (!user[0]) strncpy(user, "root", sizeof(user) - 1);
        ret = do_scp_download(host, path, user, pass, local_path);
    } else {
        /* 默认 TFTP */
        ret = do_tftp_download(host, path, local_path);
    }

    if (ret != XG_UPG_OK) return ret;

    update_progress(100);
    return XG_UPG_OK;
}

/* ============================================
 * 异步下载上下文
 * ============================================ */
static char             g_async_url[256]     = {0};
static char             g_async_localname[64] = {0};
static pthread_mutex_t  g_async_mutex = PTHREAD_MUTEX_INITIALIZER;

static void* download_async_thread(void *arg)
{
    (void)arg;
    pthread_mutex_lock(&g_async_mutex);
    char url[256], localname[64];
    strncpy(url, g_async_url, sizeof(url) - 1);
    strncpy(localname, g_async_localname, sizeof(localname) - 1);
    pthread_mutex_unlock(&g_async_mutex);

    printf("[Upgrade-Async] Starting download: url=%s local=%s\n", url, localname);
    int r = xg1x2_upgrade_download(url, localname[0] ? localname : NULL, NULL);
    printf("[Upgrade-Async] Download finished: ret=%d\n", r);
    return (void*)(intptr_t)r;
}

/**
 * @brief 异步下载（独立线程，立即返回）
 */
void xg1x2_upgrade_download_async(const char *url, const char *local_name)
{
    pthread_mutex_lock(&g_async_mutex);
    strncpy(g_async_url, url ? url : "", sizeof(g_async_url) - 1);
    strncpy(g_async_localname, local_name ? local_name : "", sizeof(g_async_localname) - 1);
    pthread_mutex_unlock(&g_async_mutex);

    pthread_t tid;
    if (pthread_create(&tid, NULL, download_async_thread, NULL) == 0) {
        pthread_detach(tid);
        printf("[Upgrade-Async] Thread started\n");
    } else {
        printf("[Upgrade-Async] pthread_create failed\n");
    }
}

/* ============================================
 * 下载接口（公开，同步版）
 * ============================================ */
int xg1x2_upgrade_download(const char *url, const char *local_name,
                           xg_upg_progress_cb cb)
{
    int ret;

    if (!url || !url[0]) {
        return XG_UPG_ERR_PARAM;
    }

    pthread_mutex_lock(&g_upg_mutex);
    if (g_upg_status.state != XG_UPG_STATE_IDLE) {
        pthread_mutex_unlock(&g_upg_mutex);
        return XG_UPG_ERR_BUSY;
    }

    g_upg_cancelled = 0;
    g_progress_cb = cb;
    g_upg_status.state = XG_UPG_STATE_DOWNLOADING;
    g_upg_status.progress = 0;
    g_upg_status.error_code = 0;
    g_upg_status.last_error[0] = '\0';
    pthread_mutex_unlock(&g_upg_mutex);

    if (cb) cb(0);
    unlink(XG_UPG_PKG_DEFAULT);

    printf("[Upgrade] Downloading: %s\n", url);
    ret = do_download(url, local_name);

    pthread_mutex_lock(&g_upg_mutex);
    if (g_upg_cancelled) {
        g_upg_status.state = XG_UPG_STATE_IDLE;
        g_upg_status.progress = 0;
        pthread_mutex_unlock(&g_upg_mutex);
        if (cb) cb(0);
        return XG_UPG_ERR_CANCELLED;
    }

    if (ret != XG_UPG_OK) {
        g_upg_status.state = XG_UPG_STATE_FAILED;
        g_upg_status.error_code = XG_UPG_ERR_DOWNLOAD;
        snprintf(g_upg_status.last_error, sizeof(g_upg_status.last_error),
                 "Download failed: %s", xg1x2_upgrade_strerror(ret));
        pthread_mutex_unlock(&g_upg_mutex);
        if (cb) cb(0);
        return XG_UPG_ERR_DOWNLOAD;
    }

    g_upg_status.state = XG_UPG_STATE_IDLE;
    g_upg_status.progress = 100;
    pthread_mutex_unlock(&g_upg_mutex);

    if (cb) cb(100);
    printf("[Upgrade] Download complete: %s\n", url);
    return XG_UPG_OK;
}

/* ============================================
 * 验证接口（调用同事回调）
 * ============================================ */
int xg1x2_upgrade_verify(const char *pkg_path,
                         xg_upg_hash_type_t hash_type,
                         const char *expected)
{
    const char *path;
    int ret;

    pthread_mutex_lock(&g_upg_mutex);
    /* 允许从 FAILED 状态重试（下载失败后可重试验证）*/
    if (g_upg_status.state != XG_UPG_STATE_IDLE &&
        g_upg_status.state != XG_UPG_STATE_FAILED) {
        pthread_mutex_unlock(&g_upg_mutex);
        return XG_UPG_ERR_BUSY;
    }
    g_upg_status.state = XG_UPG_STATE_IDLE;
    pthread_mutex_unlock(&g_upg_mutex);

    if (pkg_path && pkg_path[0]) {
        path = pkg_path;
    } else if (g_last_local_name[0]) {
        /* 使用上次下载的文件名 */
        static char auto_path[320];
        snprintf(auto_path, sizeof(auto_path), "%s/%s",
                 XG_UPG_PKG_DIR, g_last_local_name);
        path = auto_path;
    } else {
        path = XG_UPG_PKG_DEFAULT;
    }
    pthread_mutex_unlock(&g_upg_mutex);

    printf("[Upgrade] Verifying: %s (type=%d, expected=%s)\n",
           path, hash_type, expected ? expected : "none");

    pthread_mutex_lock(&g_upg_mutex);
    g_upg_status.state = XG_UPG_STATE_VERIFYING;
    g_upg_status.progress = 0;
    pthread_mutex_unlock(&g_upg_mutex);
    update_progress(10);

    if (g_verify_fn) {
        /* 优先用同事实现的验证回调 */
        printf("[Upgrade] Using colleague verify callback\n");
        update_progress(50);
        ret = g_verify_fn(path, hash_type, expected);
    } else {
        /* 使用我们自己的验证实现 */
        printf("[Upgrade] Using built-in verification\n");
        update_progress(50);
        ret = do_verify(path, hash_type, expected);
    }

    if (ret == XG_UPG_OK) {
        update_progress(100);
        pthread_mutex_lock(&g_upg_mutex);
        g_upg_status.state = XG_UPG_STATE_IDLE;
        g_upg_status.progress = 100;
        pthread_mutex_unlock(&g_upg_mutex);
        printf("[Upgrade] Verify OK\n");
    } else {
        pthread_mutex_lock(&g_upg_mutex);
        g_upg_status.state = XG_UPG_STATE_FAILED;
        g_upg_status.error_code = XG_UPG_ERR_VERIFY;
        snprintf(g_upg_status.last_error, sizeof(g_upg_status.last_error),
                 "Verify failed: %s", xg1x2_upgrade_strerror(ret));
        pthread_mutex_unlock(&g_upg_mutex);
        printf("[Upgrade] Verify failed: %s\n", xg1x2_upgrade_strerror(ret));
    }

    return ret;
}

/* ============================================
 * 执行升级接口（调用同事回调）
 * ============================================ */
int xg1x2_upgrade_apply(const char *pkg_path)
{
    const char *path;
    int ret;

    pthread_mutex_lock(&g_upg_mutex);
    /* 允许从 FAILED 状态重试 */
    if (g_upg_status.state != XG_UPG_STATE_IDLE &&
        g_upg_status.state != XG_UPG_STATE_FAILED) {
        pthread_mutex_unlock(&g_upg_mutex);
        return XG_UPG_ERR_BUSY;
    }
    g_upg_status.state = XG_UPG_STATE_IDLE;
    pthread_mutex_unlock(&g_upg_mutex);

    if (pkg_path && pkg_path[0]) {
        path = pkg_path;
    } else if (g_last_local_name[0]) {
        static char auto_path[320];
        snprintf(auto_path, sizeof(auto_path), "%s/%s",
                 XG_UPG_PKG_DIR, g_last_local_name);
        path = auto_path;
    } else {
        path = XG_UPG_PKG_DEFAULT;
    }

    printf("[Upgrade] Applying: %s\n", path);

    pthread_mutex_lock(&g_upg_mutex);
    g_upg_status.state = XG_UPG_STATE_APPLYING;
    g_upg_status.progress = 0;
    pthread_mutex_unlock(&g_upg_mutex);
    update_progress(10);

    if (g_apply_fn) {
        /* 优先用同事实现的升级回调 */
        printf("[Upgrade] Using colleague apply callback\n");
        update_progress(50);
        ret = g_apply_fn(path);
    } else {
        /* 使用我们自己的升级实现 */
        printf("[Upgrade] Using built-in apply (sunxi_flash + UBoot env)\n");
        update_progress(50);
        ret = do_apply(path);
    }

    if (ret == XG_UPG_OK) {
        update_progress(100);
        pthread_mutex_lock(&g_upg_mutex);
        g_upg_status.state = XG_UPG_STATE_REBOOTING;
        g_upg_status.progress = 100;
        pthread_mutex_unlock(&g_upg_mutex);
        printf("[Upgrade] Apply OK. Ready to reboot.\n");
    } else {
        pthread_mutex_lock(&g_upg_mutex);
        g_upg_status.state = XG_UPG_STATE_FAILED;
        g_upg_status.error_code = XG_UPG_ERR_APPLY;
        snprintf(g_upg_status.last_error, sizeof(g_upg_status.last_error),
                 "Apply failed: %s", xg1x2_upgrade_strerror(ret));
        pthread_mutex_unlock(&g_upg_mutex);
        printf("[Upgrade] Apply failed: %s\n", xg1x2_upgrade_strerror(ret));
    }

    return ret;
}

/* ============================================
 * 状态查询
 * ============================================ */
int xg1x2_upgrade_status(xg_upgrade_status_t *status)
{
    if (!status) return XG_UPG_ERR_PARAM;
    pthread_mutex_lock(&g_upg_mutex);
    memcpy(status, &g_upg_status, sizeof(xg_upgrade_status_t));
    pthread_mutex_unlock(&g_upg_mutex);
    return XG_UPG_OK;
}

/* ============================================
 * 包信息查询
 * ============================================ */
int xg1x2_upgrade_get_pkg_info(xg_upgrade_pkg_info_t *info)
{
    if (!info) return XG_UPG_ERR_PARAM;
    pthread_mutex_lock(&g_upg_mutex);
    if (g_upg_status.pkg_info.version[0] == '\0') {
        pthread_mutex_unlock(&g_upg_mutex);
        return XG_UPG_ERR_NO_PACKAGE;
    }
    memcpy(info, &g_upg_status.pkg_info, sizeof(xg_upgrade_pkg_info_t));
    pthread_mutex_unlock(&g_upg_mutex);
    return XG_UPG_OK;
}

/* ============================================
 * 取消操作
 * ============================================ */
int xg1x2_upgrade_cancel(void)
{
    pthread_mutex_lock(&g_upg_mutex);
    if (g_upg_status.state == XG_UPG_STATE_DOWNLOADING) {
        g_upg_cancelled = 1;
        pthread_mutex_unlock(&g_upg_mutex);
        printf("[Upgrade] Cancel requested\n");
        return XG_UPG_OK;
    }
    pthread_mutex_unlock(&g_upg_mutex);
    return XG_UPG_ERR;
}

/* ============================================
 * 分区操作（供同事调用）
 * ============================================ */
static int set_boot_partition(const char *partition)
{
    char cmd[256];
    printf("[Upgrade] Setting boot partition to: %s\n", partition);

    /* 更新 UBoot 环境变量（通过 fw_setenv 或直接写 /dev/mtd）*/
    snprintf(cmd, sizeof(cmd),
             "fw_setenv boot_partition %s 2>/dev/null || "
             "printf 'boot_partition=%s' > /etc/boot_partition 2>/dev/null",
             partition, partition);
    int r = system(cmd);
    if (r != 0) {
        printf("[Upgrade] Warning: failed to set boot_partition env var\n");
    }
    return (r == 0) ? XG_UPG_OK : XG_UPG_ERR;
}

int xg1x2_upgrade_get_partitions(char *active, char *standby, int len)
{
    return get_partition_from_env(active, standby, len);
}

/* ============================================
 * 重启接口（我们实现）
 * ============================================ */
/* ============================================
 * UBoot 环境变量读写（通过 fw_printenv / fw_setenv）
 * ============================================ */
static int write_uboot_env(const char *key, const char *value)
{
    char cmd[384];
    snprintf(cmd, sizeof(cmd),
             "fw_setenv %s %s 2>&1", key, value);

    printf("[Upgrade-Env] Setting: %s=%s\n", key, value);
    int ret = system(cmd);
    if (ret != 0) {
        printf("[Upgrade-Env] WARNING: fw_setenv failed (ret=%d). "
               "Check if UBoot env is writable.\n", ret);
    }
    return (ret == 0) ? XG_UPG_OK : XG_UPG_ERR;
}

static int read_uboot_env(const char *key, char *buf, int buflen)
{
    if (!key || !buf || buflen <= 0) return XG_UPG_ERR_PARAM;
    buf[0] = '\0';

    char cmd[256];
    snprintf(cmd, sizeof(cmd), "fw_printenv %s 2>/dev/null", key);

    FILE *fp = popen(cmd, "r");
    if (!fp) return XG_UPG_ERR;
    char line[256] = {0};
    char *out = fgets(line, sizeof(line), fp);
    int ret = XG_UPG_ERR;
    if (out) {
        char *eq = strchr(line, '=');
        if (eq) {
            int len = strlen(eq + 1);
            while (len > 0 && (eq[len] == '\n' || eq[len] == '\r')) len--;
            int copylen = (len < buflen - 1) ? len : buflen - 1;
            strncpy(buf, eq + 1, copylen);
            buf[copylen] = '\0';
            ret = XG_UPG_OK;
        }
    }
    pclose(fp);
    return ret;
}

/* ============================================
 * 升级包格式检测
 * 返回值: 1=目录, 0=单个文件, -1=不存在
 * ============================================ */
static int check_pkg_type(const char *path)
{
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    return S_ISDIR(st.st_mode) ? 1 : 0;
}

/* ============================================
 * 计算文件哈希（内部验证实现）
 * hash_type: 1=MD5, 2=SHA256
 * ============================================ */
static int compute_file_hash(const char *filepath,
                            xg_upg_hash_type_t hash_type,
                            char *output, int outlen)
{
    const char *cmd_fmt;
    if (hash_type == XG_UPG_HASH_SHA256) {
        cmd_fmt = "sha256sum %s 2>/dev/null | cut -d' ' -f1";
    } else {
        cmd_fmt = "md5sum %s 2>/dev/null | cut -d' ' -f1";
    }

    char cmd[512];
    snprintf(cmd, sizeof(cmd), cmd_fmt, filepath);

    FILE *fp = popen(cmd, "r");
    if (!fp) return XG_UPG_ERR;

    char hash[128] = {0};
    char *r = fgets(hash, sizeof(hash), fp);
    int ec = pclose(fp);
    if (!r || WEXITSTATUS(ec) != 0) return XG_UPG_ERR;

    int len = strlen(hash);
    while (len > 0 && (hash[len-1] == '\n' || hash[len-1] == ' ')) len--;
    hash[len] = '\0';
    strncpy(output, hash, outlen - 1);
    output[outlen - 1] = '\0';
    return XG_UPG_OK;
}

/* ============================================
 * do_verify - 我们自己的验证实现
 * ============================================ */
static int do_verify(const char *pkg_path,
                    xg_upg_hash_type_t hash_type,
                    const char *expected)
{
    struct stat st;
    char actual_hash[128] = {0};
    int ret;

    /* 检查包路径是否存在 */
    if (stat(pkg_path, &st) != 0) {
        printf("[Upgrade] Package not found: %s\n", pkg_path);
        return XG_UPG_ERR_NO_PACKAGE;
    }

    /* 如果需要校验 */
    if (expected && expected[0] != '\0') {
        if (hash_type != XG_UPG_HASH_SHA256 && hash_type != XG_UPG_HASH_MD5) {
            printf("[Upgrade] Unknown hash type: %d\n", hash_type);
            return XG_UPG_ERR_PARAM;
        }

        /* 计算实际哈希 */
        if (S_ISDIR(st.st_mode)) {
            /* 目录包：计算目录下所有 .fex 文件的哈希组合 */
            char cmd[256];
            if (hash_type == XG_UPG_HASH_SHA256) {
                snprintf(cmd, sizeof(cmd),
                         "find %s -type f -name '*.fex' -exec sha256sum {} \\; "
                         "| sort | sha256sum | cut -d' ' -f1",
                         pkg_path);
            } else {
                snprintf(cmd, sizeof(cmd),
                         "find %s -type f \\( -name '*.fex' -o -name '*.bin' \\) "
                         "-exec md5sum {} \\; | sort | md5sum | cut -d' ' -f1",
                         pkg_path);
            }
            FILE *fp = popen(cmd, "r");
            if (fp) {
                char *r = fgets(actual_hash, sizeof(actual_hash), fp);
                int ec = pclose(fp);
                if (r && WEXITSTATUS(ec) == 0) {
                    int l = strlen(actual_hash);
                    while (l > 0 && (actual_hash[l-1] == '\n' || actual_hash[l-1] == ' ')) l--;
                    actual_hash[l] = '\0';
                }
            }
        } else {
            /* 单文件包 */
            ret = compute_file_hash(pkg_path, hash_type, actual_hash, sizeof(actual_hash));
            if (ret != XG_UPG_OK) {
                printf("[Upgrade] Failed to compute hash\n");
                return XG_UPG_ERR_VERIFY;
            }
        }

        /* 比较 */
        printf("[Upgrade] Expected %s: %s\n",
               hash_type == XG_UPG_HASH_SHA256 ? "SHA256" : "MD5",
               expected);
        printf("[Upgrade] Actual   %s: %s\n",
               hash_type == XG_UPG_HASH_SHA256 ? "SHA256" : "MD5",
               actual_hash);

        if (strcmp(actual_hash, expected) != 0) {
            printf("[Upgrade] Hash mismatch! Upgrade package may be corrupted.\n");
            return XG_UPG_ERR_VERIFY;
        }
        printf("[Upgrade] Hash verified OK\n");
    }

    /* 从包目录中读取元数据（如果存在 version.txt）*/
    {
        char meta_path[384];
        char version[32] = {0}, build_date[32] = {0};
        snprintf(meta_path, sizeof(meta_path), "%s/version.txt", pkg_path);
        FILE *mf = fopen(meta_path, "r");
        if (mf) {
            char line[128];
            while (fgets(line, sizeof(line), mf)) {
                if (strncmp(line, "VERSION=", 8) == 0) {
                    strncpy(version, line + 8, sizeof(version) - 1);
                } else if (strncmp(line, "BUILD_DATE=", 11) == 0) {
                    strncpy(build_date, line + 11, sizeof(build_date) - 1);
                }
            }
            int vl = strlen(version); if (vl > 0 && version[vl-1] == '\n') version[vl-1] = '\0';
            int dl = strlen(build_date); if (dl > 0 && build_date[dl-1] == '\n') build_date[dl-1] = '\0';
            if (version[0]) {
                pthread_mutex_lock(&g_upg_mutex);
                strncpy(g_upg_status.pkg_info.version, version, sizeof(g_upg_status.pkg_info.version) - 1);
                if (build_date[0]) {
                    strncpy(g_upg_status.pkg_info.build_date, build_date,
                           sizeof(g_upg_status.pkg_info.build_date) - 1);
                }
                snprintf(g_upg_status.pkg_info.description, sizeof(g_upg_status.pkg_info.description),
                         "Verified package: %s", version);
                pthread_mutex_unlock(&g_upg_mutex);
                printf("[Upgrade] Package version: %s, build: %s\n", version, build_date);
            }
            fclose(mf);
        }
    }

    return XG_UPG_OK;
}

/* ============================================
 * do_apply - 我们自己的升级执行实现
 *
 * 升级流程（A/B 双分区）：
 * 1. 解压升级包到临时目录
 * 2. 通过 sunxi_flash 将 boot.fex 写入 boot-2 分区
 * 3. 将 rootfs.fex 写入 rootfs-2 分区
 * 4. 更新 UBoot 环境变量：
 *      boot_rootfs=1      (切换到 rootfs-2)
 *      upgrade_in_progress=1  (标记升级重启)
 * 5. 重启（由 firmware apply 命令触发）
 *
 * A/B 分区对应关系：
 *   当前 rootfs=0 (rootfs)  → 备用 rootfs-2
 *   当前 rootfs=1 (rootfs-2) → 备用 rootfs
 * ============================================ */
static int do_apply(const char *pkg_path)
{
    const char *tmp_dir = XG_UPG_TMP_DIR;
    char cmd[512];
    int ret;
    struct stat st;
    char standby_rootfs[32] = {0};
    char standby_boot[32] = {0};
    int current_rootfs;

    printf("[Upgrade-Apply] Starting apply: %s\n", pkg_path);

    /* 读取当前活动的 rootfs 分区编号 */
    {
        char val[32] = {0};
        if (read_uboot_env("boot_rootfs", val, sizeof(val)) == XG_UPG_OK) {
            current_rootfs = atoi(val);
        } else {
            current_rootfs = 0;
        }
    }
    printf("[Upgrade-Apply] Current boot_rootfs=%d\n", current_rootfs);

    /* 确定备用分区 */
    if (current_rootfs == 0) {
        strcpy(standby_rootfs, "rootfs-2");
        strcpy(standby_boot, "boot-2");
    } else {
        strcpy(standby_rootfs, "rootfs");
        strcpy(standby_boot, "boot");
    }
    printf("[Upgrade-Apply] Standby: boot=%s, rootfs=%s\n",
           standby_boot, standby_rootfs);

    /* 创建临时目录 */
    snprintf(cmd, sizeof(cmd), "mkdir -p %s", tmp_dir);
    system(cmd);

    /* 解压升级包（如果包是 .tar.gz 或 .tgz）*/
    if (stat(pkg_path, &st) == 0 && S_ISREG(st.st_mode)) {
        if (strstr(pkg_path, ".tar") || strstr(pkg_path, ".tgz") ||
            strstr(pkg_path, ".gz")) {
            printf("[Upgrade-Apply] Extracting upgrade package...\n");
            snprintf(cmd, sizeof(cmd),
                     "tar -xzf '%s' -C '%s' 2>&1", pkg_path, tmp_dir);
            ret = system(cmd);
            if (ret != 0) {
                printf("[Upgrade-Apply] WARNING: tar extract failed (ret=%d). "
                       "Assuming package is raw image.\n", ret);
            }
        } else {
            /* 假设是单个 boot.fex，直接复制 */
            snprintf(cmd, sizeof(cmd),
                     "cp '%s' '%s/boot.fex' 2>/dev/null", pkg_path, tmp_dir);
            system(cmd);
        }
    } else if (stat(pkg_path, &st) == 0 && S_ISDIR(st.st_mode)) {
        /* 包是目录：直接使用目录内容 */
        printf("[Upgrade-Apply] Package is directory, using contents directly.\n");
        tmp_dir = (char*)pkg_path;
    }

    /* 查找要写入的文件 */
    char boot_img[384] = {0}, rootfs_img[384] = {0};
    {
        const char *dirs[] = { tmp_dir, pkg_path, "." };
        const char *boot_names[] = { "boot.fex", "boot.img", "boot.bin", "Image", "uImage" };
        const char *rootfs_names[] = { "rootfs.fex", "rootfs.jffs2", "rootfs.ubifs", "rootfs.ext4" };

        for (int d = 0; d < 3; d++) {
            for (int b = 0; b < 5 && !boot_img[0]; b++) {
                char path[384];
                snprintf(path, sizeof(path), "%s/%s", dirs[d], boot_names[b]);
                if (stat(path, &st) == 0) {
                    strncpy(boot_img, path, sizeof(boot_img) - 1);
                }
            }
            for (int r = 0; r < 4 && !rootfs_img[0]; r++) {
                char path[384];
                snprintf(path, sizeof(path), "%s/%s", dirs[d], rootfs_names[r]);
                if (stat(path, &st) == 0) {
                    strncpy(rootfs_img, path, sizeof(rootfs_img) - 1);
                }
            }
        }
    }

    if (boot_img[0]) {
        printf("[Upgrade-Apply] Found boot image: %s (%ld bytes)\n",
               boot_img, (long)st.st_size);
    }
    if (rootfs_img[0]) {
        printf("[Upgrade-Apply] Found rootfs image: %s (%ld bytes)\n",
               rootfs_img, (long)st.st_size);
    }

    if (!boot_img[0] && !rootfs_img[0]) {
        printf("[Upgrade-Apply] ERROR: No boot.fex or rootfs.fex found in package\n");
        printf("[Upgrade-Apply] Package path: %s\n", pkg_path);
        return XG_UPG_ERR_APPLY;
    }

    /* 写入 boot 分区 */
    if (boot_img[0]) {
        printf("[Upgrade-Apply] Writing boot image to '%s' partition via sunxi_flash...\n",
               standby_boot);
        snprintf(cmd, sizeof(cmd),
                 "sunxi_flash write %s %s 2>&1",
                 boot_img, standby_boot);
        printf("[Upgrade-Apply] CMD: %s\n", cmd);
        ret = run_cmd_with_timeout(cmd, 300); /* 5分钟超时 */
        if (ret != 0) {
            printf("[Upgrade-Apply] WARNING: sunxi_flash write boot failed (ret=%d). "
                   "Continuing with rootfs...\n", ret);
        } else {
            printf("[Upgrade-Apply] Boot image written to '%s' OK\n", standby_boot);
        }
    }

    /* 写入 rootfs 分区 */
    if (rootfs_img[0]) {
        printf("[Upgrade-Apply] Writing rootfs image to '%s' partition via sunxi_flash...\n",
               standby_rootfs);
        snprintf(cmd, sizeof(cmd),
                 "sunxi_flash write %s %s 2>&1",
                 rootfs_img, standby_rootfs);
        printf("[Upgrade-Apply] CMD: %s\n", cmd);
        ret = run_cmd_with_timeout(cmd, 600); /* 10分钟超时 */
        if (ret != 0) {
            printf("[Upgrade-Apply] WARNING: sunxi_flash write rootfs failed (ret=%d)\n",
                   ret);
            return XG_UPG_ERR_APPLY;
        }
        printf("[Upgrade-Apply] Rootfs image written to '%s' OK\n", standby_rootfs);
    }

    /* 清理临时目录 */
    if (tmp_dir != pkg_path) {
        snprintf(cmd, sizeof(cmd), "rm -rf '%s'/*", tmp_dir);
        system(cmd);
    }

    /* 更新 UBoot 环境变量 */
    printf("[Upgrade-Apply] Updating UBoot environment variables...\n");

    /* 切换到备用 rootfs */
    ret = write_uboot_env("boot_rootfs", current_rootfs == 0 ? "1" : "0");
    if (ret != XG_UPG_OK) {
        printf("[Upgrade-Apply] WARNING: Failed to set boot_rootfs env\n");
    }

    /* 标记升级重启（Core 启动后检测此标志确认升级成功）*/
    ret = write_uboot_env("upgrade_in_progress", "1");
    if (ret != XG_UPG_OK) {
        printf("[Upgrade-Apply] WARNING: Failed to set upgrade_in_progress\n");
    }

    printf("[Upgrade-Apply] Apply completed. "
           "Partition '%s' written. "
           "boot_rootfs switched to %s. "
           "Reboot to activate.\n",
           standby_rootfs,
           current_rootfs == 0 ? "1(rootfs-2)" : "0(rootfs)");

    return XG_UPG_OK;
}

/* ============================================
 * 启动时检查升级状态
 * 由 xg1x2_upgrade_init() 调用
 *
 * 逻辑：
 * - Core 启动后立即检查 UBoot env 中的 upgrade_in_progress 标志
 * - 如果发现该标志，说明这是升级后重启：
 *     1. 确认新系统运行正常（通过 uptime 判断）
 *     2. 将 upgrade_in_progress 改为 "0"
 *     3. 将 boot_rf_count 和 boot_kl_count 清零（避免触发自动回滚）
 *     4. 写日志通知
 * - 如果未发现该标志，正常启动
 * ============================================ */
static int check_upgrade_boot_status(void)
{
    char val[32] = {0};
    struct sysinfo si;

    if (read_uboot_env("upgrade_in_progress", val, sizeof(val)) != XG_UPG_OK) {
        return XG_UPG_OK; /* 读不到认为无升级 */
    }

    if (val[0] != '1') {
        return XG_UPG_OK; /* 未处于升级后重启 */
    }

    printf("[Upgrade-Boot] Detected upgrade_in_progress=1 (system rebooted after upgrade)\n");
    printf("[Upgrade-Boot] Checking system stability...\n");

    /* 等待系统稳定（uptime > 10 秒）*/
    int stable_count = 0;
    for (int i = 0; i < 10; i++) {
        sysinfo(&si);
        if (si.uptime > 10) {
            stable_count++;
            if (stable_count >= 3) break; /* 连续3次稳定则确认 */
        }
        sleep(2);
    }

    sysinfo(&si);
    printf("[Upgrade-Boot] System uptime: %.1f seconds\n", si.uptime);

    if (si.uptime > 10) {
        /* 系统已稳定运行超过 10 秒，确认升级成功 */
        printf("[Upgrade-Boot] System is STABLE. Marking upgrade as SUCCESS.\n");
        write_uboot_env("upgrade_in_progress", "0");
        write_uboot_env("boot_rf_count", "0");
        write_uboot_env("boot_kl_count", "0");
        write_uboot_env("upgrade_ok", "1");

        xg_log(XG_LOG_INFO, LOG_SOURCE_SYSTEM,
                "Upgrade confirmed SUCCESS (system running stable for %.0fs)", si.uptime);
        printf("[Upgrade-Boot] Upgrade confirmed: OK. "
               "boot_rf_count=0, boot_kl_count=0, upgrade_ok=1\n");
    } else {
        /* 系统 uptime 太短（可能还在重启中），不处理 */
        printf("[Upgrade-Boot] System uptime too short (<10s), deferring confirmation\n");
        xg_log(XG_LOG_WARN, LOG_SOURCE_SYSTEM,
                "Upgrade in progress (boot not yet stable)");
    }

    return XG_UPG_OK;
}

int xg1x2_upgrade_reboot(void)
{
    printf("[Upgrade] Rebooting system...\n");
    xg_log(XG_LOG_WARN, LOG_SOURCE_SYSTEM, "System rebooting for upgrade");
    sleep(2);
    sync();
#if defined(__linux__)
    reboot(LINUX_REBOOT_CMD_RESTART);
#else
    system("reboot");
#endif
    return XG_UPG_OK;  /* 不会返回 */
}


/* ---- driver/stub/xg1x2_gpio_stub.c ---- */

/*
 * GPIO Stub - 用于 x86 测试，不访问实际硬件
 * 所有函数返回成功/默认值
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* 忽略 GPIO 初始化（无硬件） */
int xg_gpio_init(void) {
    printf("[GPIO Stub] init (no hardware)\n");
    return 0;
}

/* LED 控制 - 静默忽略 */
int xg_gpio_set_led(int led_id, int state) {
    return 0;
}

/* 按钮状态 - 总是返回 0（未按下） */
int xg_gpio_get_button(int btn_id) {
    return 0;
}

/* 清理 - 静默 */
void xg_gpio_cleanup(void) {}


