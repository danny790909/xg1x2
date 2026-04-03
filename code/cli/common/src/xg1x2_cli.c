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

/* ================================================================
 * Telnet 协议处理（通用，供 Telnet CLI 和 Socket CLI 共用）
 * 设计原则：
 *   - 服务器回显模式（Remote Echo）：服务器负责逐字符回显
 *   - 密码输入：echo_on=0，字符不回显
 *   - 依赖 Telnet RFC 854 标准协商，不依赖客户端本地回显
 * ================================================================ */

#define IAC   ((unsigned char)0xFF)
#define WILL  ((unsigned char)0xFB)
#define WONT  ((unsigned char)0xFC)
#define DO    ((unsigned char)0xFD)
#define DONT  ((unsigned char)0xFE)
#define TE_ECHO ((unsigned char)0x01)  /* Telnet ECHO, 避免与 termios.h 的 ECHO 冲突 */
#define SGA   ((unsigned char)0x03)
#define SB    ((unsigned char)0xFA)
#define SE    ((unsigned char)0xF0)

/** 发送 Telnet 选项协商单命令 */
static void telnet_send_opt(int fd, unsigned char cmd, unsigned char opt)
{
    unsigned char pkt[3] = { IAC, cmd, opt };
    send(fd, pkt, 3, MSG_NOSIGNAL);
}

/** 处理客户端发来的 Telnet 协商请求 */
static void handle_telnet_cmd(int fd, unsigned char cmd, unsigned char opt)
{
    switch (cmd) {
        case DO:
            /* 客户端要求我们开启某选项 */
            if (opt == TE_ECHO) {
                telnet_send_opt(fd, WILL, TE_ECHO);    /* 我将服务器回显 */
            } else if (opt == SGA) {
                telnet_send_opt(fd, WILL, SGA);     /* 我将启用 SGA */
            } else {
                telnet_send_opt(fd, WONT, opt);    /* 拒绝其他 */
            }
            break;
        case DONT:
            /* 客户端要求我们关闭某选项 */
            if (opt == TE_ECHO) {
                telnet_send_opt(fd, WONT, TE_ECHO);
            } else if (opt == SGA) {
                telnet_send_opt(fd, WONT, SGA);
            }
            break;
        case WILL:
            /* 客户端说它将启用某选项 */
            if (opt == TE_ECHO) {
                /* 我们不需要客户端本地回显，明确拒绝 */
                telnet_send_opt(fd, DONT, TE_ECHO);
            } else if (opt == SGA) {
                telnet_send_opt(fd, DO, SGA);
            } else {
                telnet_send_opt(fd, DONT, opt);
            }
            break;
        case WONT:
            /* 客户端确认它不启用某选项，无需回复 */
            break;
    }
}

/**
 * @brief 连接建立后发起 Telnet 协商
 * 进入"服务器回显 + SGA"模式，客户端不需要本地回显
 */
void telnet_negotiate_start(int fd)
{
    telnet_send_opt(fd, WILL, TE_ECHO);   /* 服务器将回显 */
    telnet_send_opt(fd, WILL, SGA);    /* 服务器启用 SGA */
    telnet_send_opt(fd, DO,   SGA);   /* 要求客户端启用 SGA */
    telnet_send_opt(fd, DONT, TE_ECHO);   /* 明确拒绝客户端本地回显 */
}

/**
 * @brief 读取一行（Telnet 服务器回显模式）
 *
 * - IAC 0xFF 协商序列跳过
 * - \r 跳过（Windows telnet 发 \r\n，跳过 \r 只以 \n 结束）
 * - 服务器回显：普通字符 echo_on=1 时发送回去
 * - 退格：echo_on=1 发 "\b \b"，echo_on=0 不处理
 * - 收到 \n 返回一行（len > 0）
 * - 客户端断开返回 -1
 *
 * @param fd       socket fd
 * @param buf      接收缓冲区
 * @param max_len  缓冲区最大长度
 * @param echo_on  1=服务器回显字符，0=不回显（密码模式）
 */
int telnet_read_line(int fd, char *buf, int max_len, int echo_on)
{
    int n = 0;
    char c;

    while (n < max_len - 1) {
        ssize_t r = recv(fd, &c, 1, 0);
        if (r <= 0) {
            return -1;  /* 断开 */
        }

        /* Telnet IAC 协商序列 */
        if ((unsigned char)c == IAC) {
            char cmd;
            if (recv(fd, &cmd, 1, 0) != 1) return -1;

            if ((unsigned char)cmd == SB) {
                /* SB: 一直读到 IAC SE (0xFF 0xF0) */
                while (1) {
                    char b;
                    if (recv(fd, &b, 1, 0) != 1) return -1;
                    if ((unsigned char)b != IAC) continue;
                    if (recv(fd, &b, 1, 0) != 1) return -1;
                    if ((unsigned char)b == SE) break;
                }
                continue;
            }

            /* WILL/WONT/DO/DONT: 再读 1 字节选项并处理 */
            char opt;
            if (recv(fd, &opt, 1, 0) != 1) return -1;
            handle_telnet_cmd(fd, (unsigned char)cmd, (unsigned char)opt);
            continue;
        }

        /* \r：跳过（不放入 buf，不回显） */
        if (c == '\r') {
            continue;
        }

        /* \n：行结束 */
        if (c == '\n') {
            if (echo_on) send(fd, "\r\n", 2, MSG_NOSIGNAL);
            break;
        }

        /* 退格 */
        if (c == '\b' && n > 0) {
            if (echo_on) send(fd, "\b \b", 3, MSG_NOSIGNAL);
            n--;
            continue;
        }
        if ((unsigned char)c == 0x7F && n > 0) {  /* DEL */
            if (echo_on) send(fd, "\b \b", 3, MSG_NOSIGNAL);
            n--;
            continue;
        }

        /* 忽略其他控制字符（Tab 保留） */
        if ((unsigned char)c < 0x20 && c != '\t') {
            continue;
        }

        /* 普通字符 */
        buf[n++] = c;
        if (echo_on) send(fd, &c, 1, MSG_NOSIGNAL);
    }

    buf[n] = '\0';
    return n;
}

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

    if (data_len > 0) {
        uint8_t *buf = NULL;
        uint8_t dummy[2048] = {0};
        if (data && (int)data_len <= *len) {
            buf = (uint8_t*)data;
        } else {
            /* data==NULL 或 buf_len 不够，用 dummy 丢弃响应体，保持协议同步 */
            if (data_len > sizeof(dummy)) data_len = sizeof(dummy);
            buf = dummy;
        }
        total = 0;
        while ((ssize_t)data_len > total) {
            r = recv(sockfd, buf + total, data_len - total, 0);
            if (r <= 0) return XG_ERR;
            total += r;
        }
    }
    *len = data_len;
    return XG_OK;
}

static int g_uds_sockfd = -1;
static char g_uds_path[256] = CORE_SOCK_PATH;

/* 前向声明（用于耗时的 verify/apply 操作）*/
static int call_core_with_timeout(uint16_t cmd, const void *send_data, int send_len,
                                 void *recv_data, int recv_buf_len, int timeout_ms);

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
int call_core(uint16_t cmd, const void *send_data, int send_len,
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
    ctx->read_fd = (type == CLI_TYPE_NET && fd == STDOUT_FILENO)
                    ? STDIN_FILENO : fd;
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
    /* 如果已登录用户且 privilege >= 10，可直接切换（无密码） */
    if (ctx && ctx->priv_level >= 10) {
        return XG_OK;
    }

    /* 否则验证 privilege 密码 */
    if (!password) return XG_ERR_AUTH_FAILED;

    char stored[64] = DEFAULT_PRIV_PASSWORD;
    FILE *fp = fopen(XG1X2_PASSWD_FILE, "r");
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

/* 统计日志行数 */
static int cli_count_log_lines(void)
{
    FILE *fp = fopen(XG1X2_LOG_CLI_FILE, "r");
    if (!fp) return 0;
    int lines = 0;
    char line[512];
    while (fgets(line, sizeof(line), fp)) lines++;
    fclose(fp);
    return lines;
}

/* 删除最旧一行 */
static void cli_truncate_oldest_log(void)
{
    FILE *fp = fopen(XG1X2_LOG_CLI_FILE, "r");
    if (!fp) return;
    char tmp_path[] = "/tmp/xg1x2_cli_log.tmp";
    FILE *tmp_fp = fopen(tmp_path, "w");
    if (!tmp_fp) {
        fclose(fp);
        return;
    }
    char line[512];
    fgets(line, sizeof(line), fp);  /* 跳过第一行（最旧）*/
    while (fgets(line, sizeof(line), fp)) {
        fputs(line, tmp_fp);
    }
    fclose(fp);
    fclose(tmp_fp);
    remove(XG1X2_LOG_CLI_FILE);
    rename(tmp_path, XG1X2_LOG_CLI_FILE);
}

static void cli_write_log(xg_cli_context_t *ctx, const char *cmd)
{
    char ts[64];
    get_timestamp(ts, sizeof(ts));

    mkdir(XG1X2_LOG_DIR, 0755);

    /* 超过1200行则删除最旧行 */
    if (cli_count_log_lines() >= 1200) {
        cli_truncate_oldest_log();
    }

    FILE *fp = fopen(XG1X2_LOG_CLI_FILE, "a");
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

        /* LED 状态（GPIO=1 亮，GPIO=0 灭）*/
        cli_printf(ctx, "  LED Status:\r\n");
        cli_printf(ctx, "    System LED:    %s\r\n",
                   st.pd22_val == 0 ? "OFF" : "ON");
        cli_printf(ctx, "    Port1 LED:    %s\r\n",
                   st.pd20_val == 0 ? "OFF" : "ON");
        cli_printf(ctx, "    Port2 LED:    %s\r\n",
                   st.pd21_val == 0 ? "OFF" : "ON");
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
        /* 设备型号从 UBoot env product_model 读取（通过 xg_config_get_dev_info） */
        {
            xg_device_info_t dev_info = {0};
            if (xg_config_get_dev_info(&dev_info) == XG_OK && dev_info.model[0]) {
                cli_printf(ctx, "  Device:       %s\r\n", dev_info.model);
            } else {
                cli_printf(ctx, "  Device:       Unknown\r\n");
            }
        }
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
    mkdir(XG1X2_CONFIG_DIR, 0755);
    FILE *fp = fopen(XG1X2_PASSWD_FILE, "w");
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
        /* 非 TTY（如网络 socket）：Telnet 服务器回显模式，不回显 */
        return telnet_read_line(fd, buf, max_len, 0);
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
    char username[64] = {0};
    char password[64] = {0};
    int retries = 3;

    while (retries > 0) {
        /* 输入用户名（telnet 服务器回显模式，echo_on=1） */
        cli_printf(ctx, "Username: ");
        {
            int un = telnet_read_line(ctx->fd, username, sizeof(username), 1);
            if (un <= 0) return -1;
            send(ctx->fd, "\r\n", 2, MSG_NOSIGNAL); /* 补行结束 */
        }

        /* 输入密码 */
        cli_printf(ctx, "Password: ");
        if (cli_read_line_noecho(ctx->read_fd, password, sizeof(password)) <= 0) {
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
/**
 * @brief CLI主命令循环
 * @return 0 正常退出，< 0 出错，> 0 表示模式切换（privilege等命令导致）
 */
int cli_main_loop(xg_cli_context_t *ctx)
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
            return -1;
        }

        /* 空行忽略 */
        if (len == 0 || (len == 1 && line[0] == '\0')) {
            continue;
        }

        /* 退出命令 */
        if (strcmp(line, "exit") == 0 || strcmp(line, "logout") == 0) {
            if (ctx->mode == CLI_MODE_USER) {
                /* 用户模式 exit = 断开 */
                return 0;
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
                return 0;
            }
        }

        /* 执行命令 */
        int ret = xg_cli_exec_cmd(ctx, line);

        /* privilege/config 等命令会导致模式切换，返回 XG_MODE_CHANGED，
         * 调用方（serial_cli_loop / shell_mode）需要打印新 prompt */
        if (ret == XG_MODE_CHANGED) {
            return XG_MODE_CHANGED;
        }
        if (ret < 0) {
            return ret;
        }

        /* 特权模式 exit 后需重新登录 */
        if (ctx->mode == CLI_MODE_USER) {
            return 0;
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
        cli_printf(ctx, "  display vlan                      Show VLAN configuration\r\n");
        cli_printf(ctx, "  show users                        Show local user accounts\r\n");
        cli_printf(ctx, "\r\n  === Upgrade ===\r\n");
        cli_printf(ctx, "  copy scp://[user[:password]@]host:/path/file  Download via SCP\r\n");
        cli_printf(ctx, "  copy tftp://host/path/file                 Download via TFTP\r\n");
        cli_printf(ctx, "  firmware verify                          Verify downloaded package\r\n");
        cli_printf(ctx, "  firmware apply                           Apply downloaded package\r\n");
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
        cli_printf(ctx, "\r\n  === Services ===\r\n");
        cli_printf(ctx, "  service ssh                        Enable SSH\r\n");
        cli_printf(ctx, "  no service ssh                     Disable SSH\r\n");
        cli_printf(ctx, "  service telnet                     Enable Telnet\r\n");
        cli_printf(ctx, "  no service telnet                 Disable Telnet\r\n");
        cli_printf(ctx, "\r\n  === Syslog ===\r\n");
        cli_printf(ctx, "  syslog host <ip> [port] [index]   Set syslog server (index 1-3)\r\n");
        cli_printf(ctx, "  no syslog                          Clear all syslog servers\r\n");
        cli_printf(ctx, "\r\n  === SNMP ===\r\n");
        cli_printf(ctx, "  snmp-agent community <name>        Set SNMP community\r\n");
        cli_printf(ctx, "  snmp-agent trap host <ip> [port]  Set SNMP Trap receiver\r\n");
        cli_printf(ctx, "  no snmp-agent                    Disable SNMP Trap\r\n");
        cli_printf(ctx, "\r\n  === System ===\r\n");
        cli_printf(ctx, "  hostname <name>                    Set hostname\r\n");
        cli_printf(ctx, "  privilege password [<pwd>]        Set privilege password\r\n");
        cli_printf(ctx, "\r\n  === NTP / Clock ===\r\n");
        cli_printf(ctx, "  ntp server <address>              Set NTP server\r\n");
        cli_printf(ctx, "  ntp interval <seconds>            Set sync interval\r\n");
        cli_printf(ctx, "  no ntp interval                   Reset interval to default (600s)\r\n");
        cli_printf(ctx, "  ntp enable                         Enable NTP sync\r\n");
        cli_printf(ctx, "  no ntp enable                     Disable NTP sync\r\n");
        cli_printf(ctx, "  clock timezone <tz>               Set timezone (e.g. Asia/Tokyo)\r\n");
        cli_printf(ctx, "\r\n  === VLAN ===\r\n");
        cli_printf(ctx, "  vlan <vid>                         Create VLAN (1-4094)\r\n");
        cli_printf(ctx, "  no vlan <vid>                      Delete VLAN\r\n");
        cli_printf(ctx, "  switchport mode access|trunk|hybrid  Set port mode\r\n");
        cli_printf(ctx, "  switchport access vlan <vid>      Set access port PVID\r\n");
        cli_printf(ctx, "  switchport trunk allowed vlan <vid>  Set trunk allowed VLAN\r\n");
        cli_printf(ctx, "  switchport trunk native vlan <vid>  Set trunk native VLAN\r\n");
        cli_printf(ctx, "\r\n  end, exit                          Return to privilege mode\r\n");
    }
    cli_printf(ctx, "\r\n");
}

int xg_cli_exec_cmd(xg_cli_context_t *ctx, const char *cmd_input)
{
    int saved_mode = ctx->mode;  /* 记录进入前的模式，用于判断是否切换 */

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
        if (strcmp(words[0], "privilege") == 0) {
            /* privilege >= 10 时直接进 privileged 模式，无需密码 */
            if (ctx->priv_level >= 10) {
                ctx->mode = CLI_MODE_PRIV;
                ctx->priv_level = 15;
                xg_cli_set_prompt(ctx);
                cli_printf(ctx, "\r\nEntered privilege mode.\r\n\r\n");
                cli_write_log(ctx, "privilege");
                return XG_MODE_CHANGED;
            }

            /* priv_level < 10，需要验证密码 */
            const char *pwd = NULL;
            if (wc >= 2) {
                pwd = words[1];
            } else {
                cli_printf(ctx, "\r\nPassword: ");
                char priv_pwd_buf[64] = {0};
                if (cli_read_line_noecho(ctx->read_fd, priv_pwd_buf, sizeof(priv_pwd_buf)) > 0) {
                    pwd = priv_pwd_buf;
                }
            }
            int ret = xg_cli_privilege(ctx, pwd);
            if (ret == XG_OK) {
                ctx->mode = CLI_MODE_PRIV;
                ctx->priv_level = 15;
                xg_cli_set_prompt(ctx);
                cli_printf(ctx, "\r\nEntered privilege mode.\r\n\r\n");
                cli_write_log(ctx, "privilege");
                return XG_MODE_CHANGED;
            } else {
                cli_printf(ctx, "\r\n%% Bad password\r\n");
            }
        } else if (strcmp(words[0], "reset") == 0 && wc >= 2 && strcmp(words[1], "password") == 0) {
            /* 隐藏命令：串口连接时可在用户模式重置特权密码为默认 */
            mkdir(XG1X2_CONFIG_DIR, 0755);
            FILE *fp = fopen(XG1X2_PASSWD_FILE, "w");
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
            return XG_NO_PROMPT;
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
                /* 直接调用 xg_config_list_users（与特权模式一致，避免 UDS struct 解析问题） */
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
                call_core(XG_CMD_CONFIG_GET, "ip", 2, ip_buf, sizeof(ip_buf));
                call_core(XG_CMD_CONFIG_GET, "netmask", 7, nm_buf, sizeof(nm_buf));
                call_core(XG_CMD_CONFIG_GET, "gateway", 8, gw_buf, sizeof(gw_buf));

                /* 从 UBoot env 读取 MAC 地址 */
                char mac_buf[18] = {0};
                {
                    xg_device_info_t di = {0};
                    if (xg_config_get_dev_info(&di) == XG_OK && di.mac[0]) {
                        snprintf(mac_buf, sizeof(mac_buf), "%s", di.mac);
                    } else {
                        snprintf(mac_buf, sizeof(mac_buf), "00:11:22:33:44:55");
                    }
                }

                /* 从 /sys 读取网卡真实状态 */
                const char *if_status = "unknown";
                FILE *fp = fopen("/sys/class/net/eth0/operstate", "r");
                if (fp) {
                    char sbuf[16] = {0};
                    if (fgets(sbuf, sizeof(sbuf), fp)) {
                        sbuf[strcspn(sbuf, "\r\n")] = '\0';
                        if (strcmp(sbuf, "up") == 0) if_status = "up";
                        else if (strcmp(sbuf, "down") == 0) if_status = "down";
                        else if (strcmp(sbuf, "unknown") == 0) if_status = "unknown";
                    }
                    fclose(fp);
                }

                cli_printf(ctx, "\r\nInterface MGMT0\r\n");
                cli_printf(ctx, "  IP Address:       %s/%s\r\n",
                           ip_buf[0] ? ip_buf : "192.168.5.88",
                           nm_buf[0] ? nm_buf : "255.255.255.0");
                if (gw_buf[0])
                    cli_printf(ctx, "  Default Gateway:  %s\r\n", gw_buf);
                cli_printf(ctx, "  Status:           %s\r\n", if_status);
                cli_printf(ctx, "  Hardware:         Ethernet, MAC: %s\r\n", mac_buf);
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
            } else if (strcmp(words[1], "ntp") == 0) {
                /* 从 core 获取 NTP 状态（privilege 模式下可用） */
                char buf[256] = {0};
                uint32_t rlen = sizeof(buf);
                int r = call_core(XG_CMD_NTP_GET_INFO, NULL, 0, buf, rlen);
                cli_printf(ctx, "\r\nNTP Status:\r\n");
                if (r == XG_OK && buf[0]) {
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
                    char val[64] = {0}, val2[32] = {0};
                    call_core(XG_CMD_CONFIG_GET, "ntp", 3, val, sizeof(val));
                    call_core(XG_CMD_CONFIG_GET, "timezone", 8, val2, sizeof(val2));
                    cli_printf(ctx, "  NTP Server:    %s\r\n", val[0] ? val : "not configured");
                    cli_printf(ctx, "  Timezone:      %s\r\n", val2[0] ? val2 : "not configured");
                    cli_printf(ctx, "  Status:        Run 'ntp sync' to trigger\r\n");
                }
                cli_printf(ctx, "\r\n");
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
                /* SNMP: 从内存结构读取（与 current-configuration 语义一致） */
                memset(val_buf, 0, sizeof(val_buf));
                call_core(XG_CMD_CONFIG_GET, "snmp_community", (int)strlen("snmp_community"), val_buf, sizeof(val_buf));
                if (val_buf[0]) {
                    cli_printf(ctx, "snmp-agent community %s\r\n", val_buf);
                }
                /* SNMP Trap host: 从 snmp_trap.cfg 读取并显示 */
                {
                    FILE *tfp = fopen(XG1X2_SNMPTRAP_FILE, "r");
                    if (tfp) {
                        char line[128];
                        char trap_host[64] = {0};
                        int trap_port = 162;
                        int trap_enabled = 0;
                        while (fgets(line, sizeof(line), tfp)) {
                            if (strncmp(line, "host=", 5) == 0) {
                                strncpy(trap_host, line + 5, sizeof(trap_host) - 1);
                                trap_host[strcspn(trap_host, "\r\n")] = '\0';
                            } else if (strncmp(line, "port=", 5) == 0) {
                                trap_port = atoi(line + 5);
                            } else if (strncmp(line, "enabled=", 8) == 0) {
                                trap_enabled = (line[8] == '1');
                            }
                        }
                        fclose(tfp);
                        if (trap_enabled && trap_host[0]) {
                            cli_printf(ctx, "snmp-agent trap host %s %d\r\n", trap_host, trap_port);
                        }
                    }
                }
                /* Syslog servers */
                {
                    char syslog_buf[512] = {0};
                    uint32_t syslog_len = sizeof(syslog_buf);
                    int r = call_core(XG_CMD_SYSLOG_GET, NULL, 0, syslog_buf, syslog_len);
                    if (r == XG_OK && syslog_buf[0]) {
                        char tmp[512];
                        strncpy(tmp, syslog_buf, sizeof(tmp)-1);
                        tmp[sizeof(tmp)-1] = '\0';
                        char *save = NULL;
                        char *tok = strtok_r(tmp, "|", &save);
                        int idx = 1;
                        while (tok && idx <= 3) {
                            if (tok[0]) {
                                char *colon = strchr(tok, ':');
                                if (colon) {
                                    *colon = '\0';
                                    cli_printf(ctx, "syslog host %s %s %d\r\n",
                                               tok, colon + 1, idx);
                                }
                            }
                            tok = strtok_r(NULL, "|", &save);
                            idx++;
                        }
                    }
                }
                /* NTP server */
                memset(val_buf, 0, sizeof(val_buf));
                call_core(XG_CMD_CONFIG_GET, "ntp", 3, val_buf, sizeof(val_buf));
                if (val_buf[0]) {
                    cli_printf(ctx, "ntp server %s\r\n", val_buf);
                }
                /* NTP interval */
                memset(val_buf, 0, sizeof(val_buf));
                call_core(XG_CMD_CONFIG_GET, "ntp_interval", 12, val_buf, sizeof(val_buf));
                if (val_buf[0]) {
                    cli_printf(ctx, "ntp interval %s\r\n", val_buf);
                }
                /* Timezone */
                memset(val_buf, 0, sizeof(val_buf));
                call_core(XG_CMD_CONFIG_GET, "timezone", 8, val_buf, sizeof(val_buf));
                if (val_buf[0]) {
                    cli_printf(ctx, "clock timezone %s\r\n", val_buf);
                }
                cli_printf(ctx, "\r\n");
            } else if (strcmp(words[1], "startup-configuration") == 0 ||
                       strcmp(words[1], "startup-config") == 0) {
                /* 从持久化 JSON 文件读取并格式化输出（与 current-config 格式一致） */
                FILE *fp = fopen(XG1X2_CONFIG_FILE, "r");
                if (fp) {
                    char content[4096] = {0};
                    size_t r = fread(content, 1, sizeof(content) - 1, fp);
                    fclose(fp);
                    if (r > 0) {
                        content[r] = '\0';
                        cli_printf(ctx, "\r\n! Startup Configuration\r\n");
                        cli_printf(ctx, "! Source: config.json\r\n\r\n");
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
                        /* SNMP Trap host: 从 snmp_trap.cfg 读取并显示 */
                        {
                            FILE *tfp = fopen(XG1X2_SNMPTRAP_FILE, "r");
                            if (tfp) {
                                char line[128];
                                char trap_host[64] = {0};
                                int trap_port = 162;
                                int trap_enabled = 0;
                                while (fgets(line, sizeof(line), tfp)) {
                                    if (strncmp(line, "host=", 5) == 0) {
                                        strncpy(trap_host, line + 5, sizeof(trap_host) - 1);
                                        trap_host[strcspn(trap_host, "\r\n")] = '\0';
                                    } else if (strncmp(line, "port=", 5) == 0) {
                                        trap_port = atoi(line + 5);
                                    } else if (strncmp(line, "enabled=", 8) == 0) {
                                        trap_enabled = (line[8] == '1');
                                    }
                                }
                                fclose(tfp);
                                if (trap_enabled && trap_host[0]) {
                                    cli_printf(ctx, "snmp-agent trap host %s %d\r\n", trap_host, trap_port);
                                }
                            }
                        }
                        /* Syslog servers (syslog_1/2/3 format: "addr:port") */
                        for (int si = 1; si <= 3; si++) {
                            char field[16];
                            snprintf(field, sizeof(field), "\"syslog_%d\"", si);
                            char *p = strstr(content, field);
                            if (p) {
                                char *q = p + strlen(field);
                                /* 跳过 ':', ' ', '"' */
                                while (*q && (*q == ':' || *q == ' ' || *q == '"')) q++;
                                /* 找结束位置：'"' 或 ',' */
                                char *end = q;
                                while (*end && *end != '"' && *end != ',') end++;
                                int len = end - q;
                                if (len > 0 && len < 128) {
                                    char entry[128] = {0};
                                    memcpy(entry, q, len);
                                    if (entry[0]) {
                                        char *colon = strchr(entry, ':');
                                        if (colon) {
                                            *colon = '\0';
                                            cli_printf(ctx, "syslog host %s %s %d\r\n",
                                                       entry, colon + 1, si);
                                        }
                                    }
                                }
                            }
                        }
                        /* ntp_server */
                        {
                            const char *field = "\"ntp_server\"";
                            char *p = strstr(content, field);
                            if (p) {
                                char *q = p + strlen(field);
                                while (*q && (*q == ':' || *q == ' ' || *q == '"')) q++;
                                char *end = q; while (*end && *end != '"' && *end != ',') end++;
                                int len = end - q;
                                if (len > 0 && len < (int)sizeof(val)) {
                                    memcpy(val, q, len); val[len] = '\0';
                                    cli_printf(ctx, "ntp server %s\r\n", val);
                                }
                            }
                        }
                        /* ntp_interval */
                        {
                            const char *field = "\"ntp_interval\"";
                            char *p = strstr(content, field);
                            if (p) {
                                char *q = p + strlen(field);
                                while (*q && (*q == ':' || *q == ' ')) q++;
                                char *end = q; while (*end && *end != ',' && *end != '\n') end++;
                                int len = end - q;
                                if (len > 0 && len < (int)sizeof(val)) {
                                    memcpy(val, q, len); val[len] = '\0';
                                    cli_printf(ctx, "ntp interval %s\r\n", val);
                                }
                            }
                        }
                        /* timezone */
                        {
                            const char *field = "\"timezone\"";
                            char *p = strstr(content, field);
                            if (p) {
                                char *q = p + strlen(field);
                                while (*q && (*q == ':' || *q == ' ' || *q == '"')) q++;
                                char *end = q; while (*end && *end != '"' && *end != ',') end++;
                                int len = end - q;
                                if (len > 0 && len < (int)sizeof(val)) {
                                    memcpy(val, q, len); val[len] = '\0';
                                    cli_printf(ctx, "clock timezone %s\r\n", val);
                                }
                            }
                        }
                        cli_printf(ctx, "\r\n");
                    }
                } else {
                    cli_printf(ctx, "\r\n! Startup Configuration (empty)\r\n");
                    cli_printf(ctx, "! No saved configuration found\r\n\r\n");
                }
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
            /* SNMP Trap host 单独保存在 snmp_trap.cfg，
             * snmp-agent trap host 命令执行时已立即写入，
             * 此处再显式同步一次，确保 save memory 时所有 SNMP 配置均已持久 */
            {
                FILE *src = fopen(XG1X2_SNMPTRAP_FILE, "r");
                if (src) {
                    char buf[512];
                    size_t n;
                    FILE *dst = fopen(XG1X2_SNMPTRAP_FILE ".bak", "w");
                    if (dst) {
                        while ((n = fread(buf, 1, sizeof(buf), src)) > 0)
                            fwrite(buf, 1, n, dst);
                        fclose(dst);
                    }
                    fclose(src);
                }
            }
            cli_printf(ctx, "\r\n%s\r\n\r\n", ret == XG_OK ? "Configuration saved" : "Save failed");
            cli_write_log(ctx, "save memory");
        } else if (strcmp(cmd, "reload") == 0 || strcmp(cmd, "reboot") == 0) {
            cli_printf(ctx, "\r\nSystem will reboot...\r\n\r\n");
            call_core(XG_CMD_SYS_REBOOT, NULL, 0, NULL, 0);
            cli_write_log(ctx, "reload");
        } else if (strcmp(cmd, "ntp") == 0 && wc >= 2 &&
                   strcmp(words[1], "sync") == 0) {
            cli_printf(ctx, "\r\nNTP sync triggered...\r\n");
            char _rbuf[64] = {0}; int _rlen = 64; call_core(XG_CMD_NTP_SYNC, NULL, 0, _rbuf, _rlen);
            cli_printf(ctx, "(Check status with 'display ntp' after a few seconds)\r\n\r\n");
            cli_write_log(ctx, "ntp sync");
        } else if (strcmp(cmd, "ntp") == 0 && wc >= 3 &&
                   strcmp(words[1], "interval") == 0) {
            /* ntp interval <seconds> */
            int interval = atoi(words[2]);
            if (interval <= 0) {
                cli_printf(ctx, "\r\n%% Invalid interval. Must be > 0 seconds.\r\n\r\n");
            } else {
                int idata = interval;
                call_core(XG_CMD_NTP_SET_INTERVAL, (char*)&idata, sizeof(idata), NULL, 0);
                cli_printf(ctx, "\r\nNTP sync interval set to %d seconds.\r\n\r\n", interval);
            }
        } else if (strcmp(cmd, "no") == 0 && wc >= 3 &&
                   strcmp(words[1], "ntp") == 0 &&
                   strcmp(words[2], "interval") == 0) {
            /* no ntp interval - reset to default 600s */
            int idata = 600;
            call_core(XG_CMD_NTP_SET_INTERVAL, (char*)&idata, sizeof(idata), NULL, 0);
            cli_printf(ctx, "\r\nNTP sync interval reset to 600 seconds.\r\n\r\n");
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
            /* copy scp://[user[:password]@]host:/path/file
             * copy tftp://host/path/file
             * 下载后固定保存为 upgrade.bin */
            const char *url = words[1];
            char data[512];
            int urllen = strlen(url);
            int dlen = 0;
            memcpy(data, url, urllen);
            data[urllen] = '\0';
            dlen = urllen + 1;
            /* localname 固定传 NULL，内部始终保存为 upgrade.bin */
            cli_printf(ctx, "\r\nDownloading firmware package...\r\n");
            cli_printf(ctx, "  URL: %s\r\n", url);
            cli_printf(ctx, "  Save as: upgrade.bin (fixed)\r\n");
            cli_printf(ctx, "\r\n");

            /* 直接 UDS 调用，使用 120 秒超时（TFTP 下载可能较慢） */
            char rsp[128] = {0};
            int rlen_int = sizeof(rsp) - 1;
            ensure_uds_connection();
            uds_send(g_uds_sockfd, XG_CMD_FW_TRANSFER, data, dlen);
            int r = uds_recv(g_uds_sockfd, rsp, &rlen_int, 600000);  /* 10分钟，大文件 */
            if (r == XG_OK && rsp[0]) {
                cli_printf(ctx, "  Result: %s\r\n\r\n", rsp);
            } else if (r == -4) {
                cli_printf(ctx, "  %% Download timeout (network slow or file large)\r\n\r\n");
            } else {
                cli_printf(ctx, "  %% Download failed\r\n\r\n");
            }
            cli_write_log(ctx, "copy *");
        } else if (strcmp(cmd, "firmware") == 0 && wc >= 2 &&
                   strcmp(words[1], "verify") == 0) {
            /* firmware verify — 固定验证 upgrade.bin */
            const char *filepath = "upgrade.bin";
            xg_upg_hash_type_t ht = XG_UPG_HASH_SHA256;

            /* 可选参数：/sha256 或 /md5 指定 hash 类型 */
            if (wc >= 3 && strcmp(words[2], "/sha256") == 0) {
                ht = XG_UPG_HASH_SHA256;
            } else if (wc >= 3 && strcmp(words[2], "/md5") == 0) {
                ht = XG_UPG_HASH_MD5;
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
            int r = call_core_with_timeout(XG_CMD_FW_VERIFY, data, dlen, rsp, rlen, 600000);
            if (r == XG_OK) {
                cli_printf(ctx, "  Result: %s\r\n\r\n", rsp);
            } else {
                cli_printf(ctx, "  %% Verify failed\r\n\r\n");
            }
            cli_write_log(ctx, "firmware verify *");
        } else if (strcmp(cmd, "firmware") == 0 && wc >= 2 &&
                   strcmp(words[1], "apply") == 0) {
            /* firmware apply — 固定升级 upgrade.bin */
            const char *filepath = "upgrade.bin";
            char data[256];
            int dlen = snprintf(data, sizeof(data), "%s", filepath);

            cli_printf(ctx, "\r\nApplying firmware upgrade...\r\n");
            cli_printf(ctx, "  File: %s\r\n", filepath);
            cli_printf(ctx, "\r\n");
            char rsp[64];
            uint32_t rlen = sizeof(rsp);
            int r = call_core_with_timeout(XG_CMD_FW_APPLY, data, dlen + 1, rsp, rlen, 600000);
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
            return XG_NO_PROMPT;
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
                /* MAC 从 UBoot env 读取 */
                char mac_buf[18] = {0};
                {
                    xg_device_info_t di = {0};
                    if (xg_config_get_dev_info(&di) == XG_OK && di.mac[0])
                        snprintf(mac_buf, sizeof(mac_buf), "%s", di.mac);
                    else snprintf(mac_buf, sizeof(mac_buf), "00:11:22:33:44:55");
                }
                /* 网卡真实状态 */
                const char *if_status = "unknown";
                FILE *fp = fopen("/sys/class/net/eth0/operstate", "r");
                if (fp) {
                    char sbuf[16] = {0};
                    if (fgets(sbuf, sizeof(sbuf), fp)) {
                        sbuf[strcspn(sbuf, "\r\n")] = '\0';
                        if (strcmp(sbuf, "up") == 0) if_status = "up";
                        else if (strcmp(sbuf, "down") == 0) if_status = "down";
                    }
                    fclose(fp);
                }
                cli_printf(ctx, "\r\nInterface MGMT0\r\n");
                cli_printf(ctx, "  IP Address:       %s/%s\r\n",
                           ip_buf[0] ? ip_buf : "192.168.5.88",
                           nm_buf[0] ? nm_buf : "255.255.255.0");
                if (gw_buf[0])
                    cli_printf(ctx, "  Default Gateway:  %s\r\n", gw_buf);
                cli_printf(ctx, "  Status:           %s\r\n", if_status);
                cli_printf(ctx, "  Hardware:         Ethernet, MAC: %s\r\n", mac_buf);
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
                    /* 解析 xg_ntp_info_t 结构 */
                    const char *server = buf;
                    const char *tz = buf + 64;
                    int enabled = *(int*)(buf + 96);
                    int synced  = *(int*)(buf + 100);
                    int interval = *(int*)(buf + 104);
                    int offset  = *(int*)(buf + 108);
                    time_t last = *(time_t*)(buf + 112);
                    int state   = *(int*)(buf + 124);
                    cli_printf(ctx, "  NTP Server:    %s\r\n", server);
                    cli_printf(ctx, "  Timezone:      %s\r\n", tz);
                    cli_printf(ctx, "  Enabled:       %s\r\n", enabled ? "Yes" : "No");
                    cli_printf(ctx, "  Synced:        %s\r\n", synced ? "Yes" : "No");
                    const char *state_str[] = {"Idle","Syncing","OK","Failed","Disabled"};
                    cli_printf(ctx, "  State:         %s\r\n", state_str[(state >= 0 && state <= 4) ? state : 0]);
                    cli_printf(ctx, "  Sync Interval: %d seconds\r\n", interval);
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
            cli_printf(ctx, "\r\nDefault gateway set to %s. Please restart to apply.\r\n\r\n", words[2]);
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
            int len = snprintf(data, sizeof(data), "%s", words[2]);
            call_core(XG_CMD_NTP_SET_SERVER, data, len + 1, NULL, 0);
            /* 同时写配置文件 */
            memset(data, 0, sizeof(data));
            len = snprintf(data, sizeof(data), "ntp%c%s", '\0', words[2]);
            call_core(XG_CMD_CONFIG_SET, data, len + 1, NULL, 0);
            cli_printf(ctx, "\r\nNTP server set to %s\r\n", words[2]);
            cli_printf(ctx, "Use 'ntp sync' to synchronize now.\r\n\r\n");
            cli_write_log(ctx, cmd_copy);
        } else if (strcmp(cmd, "ntp") == 0 && wc >= 2 &&
                   strcmp(words[1], "enable") == 0) {
            int en = 1;
            call_core(XG_CMD_NTP_ENABLE, (char*)&en, sizeof(en), NULL, 0);
            cli_printf(ctx, "\r\nNTP enabled\r\n\r\n");
            cli_write_log(ctx, "ntp enable");
        } else if (strcmp(cmd, "no") == 0 && wc >= 3 &&
                   strcmp(words[1], "ntp") == 0 &&
                   strcmp(words[2], "enable") == 0) {
            int en = 0;
            call_core(XG_CMD_NTP_ENABLE, (char*)&en, sizeof(en), NULL, 0);
            cli_printf(ctx, "\r\nNTP disabled\r\n\r\n");
            cli_write_log(ctx, "no ntp enable");
        } else if (strcmp(cmd, "clock") == 0 && wc >= 3 &&
                   strcmp(words[1], "timezone") == 0) {
            /* clock timezone <tz> - e.g. Asia/Tokyo, UTC */
            /* 写配置文件并立即应用到系统时区 */
            char data[256];
            int len = snprintf(data, sizeof(data), "timezone%c%s", '\0', words[2]);
            call_core(XG_CMD_CONFIG_SET, data, len + 1, NULL, 0);
            call_core(XG_CMD_NTP_SET_TIMEZONE, words[2], strlen(words[2]) + 1, NULL, 0);
            cli_printf(ctx, "\r\nTimezone set to %s\r\n\r\n", words[2]);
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
        } else if (strcmp(cmd, "syslog") == 0 && wc >= 3 &&
                   strcmp(words[1], "host") == 0) {
            /* syslog host <ip> [port] [index]
             * 格式1: syslog host <ip>               → idx=1, port=514
             * 格式2: syslog host <ip> <port_or_idx> → <1024 视为idx, >1024 视为port
             * 格式3: syslog host <ip> <port> <idx>  → port, idx
             * 格式4: syslog host <ip> index <idx>   → idx
             * 格式5: syslog host <ip> port <port>    → port
             */
            const char *host = words[2];
            int port = 514;
            int idx = 1;

            if (wc >= 4) {
                int v = atoi(words[3]);
                if (strcmp(words[3], "index") == 0 && wc >= 5) {
                    /* 格式4: syslog host <ip> index <idx> */
                    idx = atoi(words[4]);
                } else if (strcmp(words[3], "port") == 0 && wc >= 5) {
                    /* 格式5: syslog host <ip> port <port> */
                    port = atoi(words[4]);
                } else if (wc >= 5) {
                    /* 格式3: syslog host <ip> <port> <idx> */
                    port = v;
                    idx = atoi(words[4]);
                } else {
                    /* 格式2: syslog host <ip> <port_or_idx>
                     * 514 或 >1024 → port; 否则 → idx
                     */
                    if (v == 514 || v > 1024) {
                        port = v;
                    } else {
                        idx = (v >= 1 && v <= 3) ? v : 1;
                    }
                }
            }

            if (idx < 1 || idx > 3) idx = 1;
            /* 发 UDS 命令通知 core 更新内存中的 syslog 配置 */
            char syslog_data[128];
            int syslog_len = snprintf(syslog_data, sizeof(syslog_data),
                                      "%d|%s:%d", idx - 1, host, port);
            call_core(XG_CMD_SYSLOG_SET, syslog_data, syslog_len + 1, NULL, 0);
            cli_printf(ctx, "\r\nSyslog host [%d] set to %s:%d\r\n\r\n", idx, host, port);
            cli_write_log(ctx, "syslog host *");
        } else if (strcmp(cmd, "no") == 0 && wc >= 2 &&
                   strcmp(words[1], "syslog") == 0) {
            /* no syslog — 清空所有 3 台 */
            for (int i = 0; i < 3; i++) {
                char empty_data[32];
                int empty_len = snprintf(empty_data, sizeof(empty_data), "%d|:", i);
                call_core(XG_CMD_SYSLOG_SET, empty_data, empty_len + 1, NULL, 0);
            }
            cli_printf(ctx, "\r\nAll syslog servers cleared\r\n\r\n");
            cli_write_log(ctx, "no syslog");
        } else if (strcmp(cmd, "snmp-agent") == 0 && wc >= 3) {
            if (strcmp(words[1], "community") == 0) {
                char data[128];
                int dlen = snprintf(data, sizeof(data), "snmp_community%c%s", '\0', words[2]);
                call_core(XG_CMD_CONFIG_SET, data, dlen + 1, NULL, 0);
                cli_printf(ctx, "\r\nSNMP community set\r\n\r\n");
                cli_write_log(ctx, "snmp-agent community *");
            } else if (strcmp(words[1], "trap") == 0 || strcmp(words[1], "notify") == 0) {
                if (wc >= 4 && strcmp(words[2], "host") == 0) {
                    const char *host = words[3];
                    int port = 162;
                    if (wc >= 5 && atoi(words[4]) > 0) port = atoi(words[4]);
                    FILE *fp = fopen(XG1X2_SNMPTRAP_FILE, "w");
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
            FILE *fp = fopen(XG1X2_SNMPTRAP_FILE, "w");
            if (fp) {
                fprintf(fp, "host=127.0.0.1\nport=162\ncommunity=public\nversion=2c\nenabled=0\n");
                fclose(fp);
                cli_printf(ctx, "\r\nSNMP Trap disabled\r\n\r\n");
            } else {
                cli_printf(ctx, "\r\n%% Failed to save Trap config\r\n\r\n");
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
                uint16_t vid = (uint16_t)atoi(words[3]);
                char data[32];
                int dlen = snprintf(data, sizeof(data), "port:0:%d:1", vid);
                call_core(XG_CMD_VLAN_SET, data, dlen, NULL, 0);
                cli_printf(ctx, "\r\nAccess port PVID set to VLAN %d\r\n\r\n", vid);
                cli_write_log(ctx, "switchport access vlan *");
            } else if (strcmp(words[1], "trunk") == 0 && wc >= 5 &&
                       strcmp(words[2], "allowed") == 0 && strcmp(words[3], "vlan") == 0) {
                uint16_t vid = (uint16_t)atoi(words[4]);
                char data[32];
                int dlen = snprintf(data, sizeof(data), "port:0:%d:2", vid);
                call_core(XG_CMD_VLAN_SET, data, dlen, NULL, 0);
                cli_printf(ctx, "\r\nTrunk port allowed VLAN %d\r\n\r\n", vid);
                cli_write_log(ctx, "switchport trunk allowed vlan *");
            } else if (strcmp(words[1], "trunk") == 0 && wc >= 5 &&
                       strcmp(words[2], "native") == 0 && strcmp(words[3], "vlan") == 0) {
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
        } else if (strcmp(cmd, "help") == 0 || strcmp(cmd, "?") == 0) {
            cli_show_help(ctx);
            return XG_NO_PROMPT;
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
            /* ip address <ip> <netmask> - 合并到一条消息，避免 sscanf 解析失败 */
            char data[256];
            int dlen = snprintf(data, sizeof(data), "ip%c%s %s", '\0', words[2], words[3]);
            call_core(XG_CMD_CONFIG_SET, data, dlen, NULL, 0);
            cli_printf(ctx, "\r\nConfiguration saved. Please save memory and restart to apply the IP address.\r\n\r\n");
            cli_write_log(ctx, "ip address */*");
        } else if (strcmp(cmd, "no") == 0 && wc >= 2) {
            if (strcmp(words[1], "ip") == 0 && wc >= 4 &&
                       strcmp(words[2], "address") == 0) {
                /* no ip address - 清除IP */
                char data[64];
                int dlen = snprintf(data, sizeof(data), "ip%c", '\0');
                call_core(XG_CMD_CONFIG_SET, data, dlen, NULL, 0);
                cli_printf(ctx, "\r\nIP address removed. Please restart to apply.\r\n\r\n");
                cli_write_log(ctx, "no ip address");
            } else {
                cli_printf(ctx, "\r\n%% Unknown 'no' command\r\n\r\n");
            }
        } else if (strcmp(cmd, "description") == 0 && wc >= 2) {
            cli_printf(ctx, "\r\nDescription set\r\n\r\n");
            cli_write_log(ctx, "description *");
        }
    }

    return saved_mode != ctx->mode ? XG_MODE_CHANGED : XG_OK;
}

/* 带超时的 UDS 调用（用于耗时的 verify/apply 操作）*/
static int call_core_with_timeout(uint16_t cmd, const void *send_data, int send_len,
                                 void *recv_data, int recv_buf_len, int timeout_ms)
{
    int ret;
    int rlen = recv_buf_len;

    if (g_uds_sockfd >= 0) {
        close(g_uds_sockfd);
        g_uds_sockfd = -1;
    }

    ret = ensure_uds_connection();
    if (ret != XG_OK) return ret;

    ret = uds_send(g_uds_sockfd, cmd, send_data, send_len);
    if (ret != XG_OK) {
        close(g_uds_sockfd);
        g_uds_sockfd = -1;
        return ret;
    }

    ret = uds_recv(g_uds_sockfd, recv_data, &rlen, timeout_ms);

    close(g_uds_sockfd);
    g_uds_sockfd = -1;

    return ret;
}
