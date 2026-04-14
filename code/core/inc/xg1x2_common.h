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
#define XG1X2_VERSION_BUILD  0
#define XG1X2_VERSION_STR    "1.0.0"

/* ============================================
 * 路径定义（真实产品路径）
 * ============================================ */
/* UDS socket - 使用 /var/run（Linux标准）*/
#define XG1X2_RUN_DIR         "/var/run/xg1x2"
#define XG1X2_CORE_SOCK       "/var/run/xg1x2/xg1x2_core.sock"

/* 程序安装目录 */
#define XG1X2_BIN_DIR         "/usr/bin"

/* ============================================
 * 存储信息分区挂载根目录（统一修改点）
 * ============================================ */
#define XG_UDISK_ROOT      "/mnt/UDISK/xg1x2"

/* ============================================
 * 配置文件目录
 * ============================================ */
#define XG_RUN_DIR         "/var/run/xg1x2"
#define XG_UDS_SOCKET_PATH XG_RUN_DIR    "/xg1x2_core.sock"
#define XG_CORE_PID_FILE   XG_RUN_DIR    "/xg1x2_core.pid"
#define XG_SWITCH_FIFO     XG_RUN_DIR    "/switch_event.fifo"


/* 配置/参数目录 - 真实产品使用 */
#define XG1X2_CONFIG_DIR      XG_UDISK_ROOT "/param"
#define XG1X2_CONFIG_FILE     XG1X2_CONFIG_DIR "/config.json"
#define XG1X2_PASSWD_FILE     XG1X2_CONFIG_DIR "/cli_passwd"
/* snmp trap 配置文件 */
#define XG1X2_SNMPTRAP_FILE   XG1X2_CONFIG_DIR "/snmp_trap.cfg"


/* 日志目录 - 真实产品使用 */
#define XG1X2_LOG_DIR         XG_UDISK_ROOT "/log"
#define XG1X2_LOG_CLI_FILE    XG1X2_LOG_DIR "/cli_ops.log"
#define XG1X2_LOG_SYS_FILE    XG1X2_LOG_DIR "/xg1x2.log"

/* 临时/升级目录 */
#define XG1X2_UPG_DIR          XG_UDISK_ROOT "/upgrade"
#define XG1X2_UPG_PKG_DIR     XG1X2_UPG_DIR "/pkg"
#define XG1X2_UPG_TMP_DIR     XG1X2_UPG_DIR "/tmp"

/* scripts dir */
#define XG1X2_SCRIPTS_DIR     XG_UDISK_ROOT "/scripts"

/* ============================================
 * 光开关定义（详细定义见 driver/inc/xg1x2_gpio.h）
 * ============================================ */

/* ============================================
 * 错误码定义
 * ============================================ */
#define XG_OK                 0
#define XG_MODE_CHANGED       2
#define XG_NO_PROMPT          3   /* help 命令执行后由主循环跳过 prompt */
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
#define XG_CMD_XGLOG_GET      4002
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
#define XG_CMD_NTP_SET_TIMEZONE 8003
#define XG_CMD_SYSLOG_GET     8007   /* 获取 syslog 服务器配置 */
#define XG_CMD_SYSLOG_SET     8008   /* 设置 syslog 服务器配置 */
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
    char        cli_passwd[64];   /* privilege 模式密码 */
    char        prompt_name[64];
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
    char        syslog_addr[6][64];
    int         syslog_port;
    char        timezone[32];
    char        ntp_server[64];    /* NTP 服务器地址 */
    char        serial_dev[64];   /* 串口CLI设备路径，默认/dev/ttyAS0 */
    char        reserved[128];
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
