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
    int         fd;         /* 写输出用的 fd */
    int         read_fd;    /* 读输入用的 fd（SSH时与fd不同） */
    char        prompt_name[64];    // 提示词前缀（xg_config_get_prompt_name 读取）
    char        prompt[128];
    int         mode;
    int         priv_level;
    char        hostname[64];    /* 动态hostname */
    char        cli_user[32];    /* 当前登录用户 */
    char        if_name[32];     /* 当前interface名称（config-if模式）*/
    int         skip_next_prompt; /* privilege 进入后主循环已发过 prompt，勿重复发送 */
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
int cli_main_loop(xg_cli_context_t *ctx);
int call_core(uint16_t cmd, const void *send_data, int send_len,
               void *recv_data, int recv_buf_len);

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

/* ============================================
 * Telnet 协议处理（通用）
 * ============================================ */
/**
 * @brief 连接建立后发起 Telnet 协商
 * 发送 WILL ECHO + WILL SGA + DO SGA + DONT ECHO
 * 进入"服务器回显 + SGA"模式
 */
void telnet_negotiate_start(int fd);

/**
 * @brief Telnet 模式读取一行（服务器回显）
 *
 * @param fd        socket fd
 * @param buf       接收缓冲区
 * @param max_len   缓冲区最大长度
 * @param echo_on   1=服务器回显字符，0=不回显（密码模式）
 * @return 读取的字节数，<=0 表示失败
 */
int telnet_read_line(int fd, char *buf, int max_len, int echo_on);

/**
 * @brief 从 fd 读取一行（无回显，用于密码）
 * @param fd       文件描述符
 * @param buf      接收缓冲区
 * @param max_len  缓冲区最大长度
 * @return 读取的字节数，<=0 表示失败
 */
int cli_read_line_noecho(int fd, char *buf, int max_len);

#endif /* _XG1X2_CLI_H_ */
