/**
 * @file xg1x2_cli_serial.c
 * @brief 串口CLI程序
 *
 * 架构：串口CLI是"哑终端"，只负责字符的输入和输出。
 * 所有业务逻辑（登录验证/命令执行）都在 core 服务程序中。
 * 串口CLI通过 UDS 与 core 通信，方式与 Telnet CLI 完全相同。
 *
 * 通信流程：
 *   串口输入 → 串口CLI → UDS → core服务 → 业务处理 → UDS响应 → 串口输出
 *
 * 用法：xg1x2_cli_serial [设备名] [波特率]
 *       默认: /dev/ttyAS0 115200
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <errno.h>
#include <signal.h>
#include <sys/select.h>
#include <time.h>
#include "xg1x2_config.h"

#include "xg1x2_cli.h"
#include "../../core/inc/xg1x2_common.h"

#define DEFAULT_SERIAL_DEV   "/dev/ttyAS0"
#define DEFAULT_BAUD        115200

/* 从配置文件读取 serial_dev */
static const char* get_serial_dev_from_config(void)
{
    static char dev_buf[64] = DEFAULT_SERIAL_DEV;
    FILE *fp = fopen(XG1X2_CONFIG_FILE, "r");
    if (!fp) return dev_buf;
    char buf[4096] = {0};
    size_t r = fread(buf, 1, sizeof(buf) - 1, fp);
    fclose(fp);
    if (r == 0) return dev_buf;
    buf[r] = '\0';
    char *p = strstr(buf, "\"serial_dev\"");
    if (!p) return dev_buf;
    p += strlen("\"serial_dev\"");
    while (*p && (*p == ':' || *p == ' ' || *p == '"')) p++;
    char *end = p;
    while (*end && *end != '"' && *end != ',' && *end != '}') end++;
    int len = end - p;
    if (len > 0 && len < (int)sizeof(dev_buf) - 1) {
        memcpy(dev_buf, p, len);
        dev_buf[len] = '\0';
    }
    return dev_buf;
}

static volatile int g_running = 1;

static void signal_handler(int signo)
{
    (void)signo;
    g_running = 0;
}

/* ================================================================
 * 串口配置
 * ================================================================ */

static speed_t parse_baud(int baud)
{
    switch (baud) {
        case 9600:   return B9600;
        case 19200:  return B19200;
        case 38400:  return B38400;
        case 57600:  return B57600;
        case 115200: return B115200;
        case 230400: return B230400;
        default:     return B115200;
    }
}

static int setup_serial(int fd, speed_t baud)
{
    struct termios tty;
    if (tcgetattr(fd, &tty) != 0) {
        return -1;
    }

    /* 设置波特率 */
    cfsetispeed(&tty, baud);
    cfsetospeed(&tty, baud);

    /* 控制模式：8N1，无硬件流控，使能接收，使能调制解调器信号 */
    tty.c_cflag &= ~PARENB;       /* 无校验 */
    tty.c_cflag &= ~CSTOPB;       /* 1位停止位 */
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;            /* 8位数据位 */
    tty.c_cflag &= ~CRTSCTS;      /* 关闭硬件流控（RTS/CTS）*/
    tty.c_cflag |= CREAD | CLOCAL;/* 使能接收，忽略调制解调器控制线 */

    /* 本地模式：关闭规范模式、ECHO、信号 */
    tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);

    /* 输入模式：关闭软件流控，关闭CR/NL映射 */
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);  /* 关闭软件流控 */
    tty.c_iflag &= ~(INLCR | ICRNL | IGNCR); /* 关闭换行转换 */

    /* 输出模式：关闭输出处理 */
    tty.c_oflag &= ~OPOST;

    /* 读取超时：VMIN=1（至少1字节） + VTIME=2（200ms超时） */
    /* 与同事 uart0_test.c 保持一致，解决长时间无数据时阻塞问题 */
    tty.c_cc[VMIN] = 1;
    tty.c_cc[VTIME] = 2;   /* 2 * 100ms = 200ms */

    /* 刷新缓冲区后应用设置 */
    tcflush(fd, TCIOFLUSH);
    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        return -1;
    }
    return 0;
}

/* ================================================================
 * 串口行读取（带回显）
 *
 * 规则：
 *   - 换行：\r 或 \n 结束，回车换行
 *   - 退格：\b 删除一个字符
 *   - 控制字符：忽略（除了 Tab）
 * ================================================================ */

static int read_serial_line(int fd, char *buf, int max_len)
{
    int n = 0;
    char c;

    while (n < max_len - 1) {
        ssize_t r = read(fd, &c, 1);
        if (r < 0) {
            if (errno == EINTR || errno == EAGAIN) {
                continue;  /* VTIME超时或其他临时错误，重试 */
            }
            return -1;  /* 真正的串口断开 */
        }
        if (r == 0) {
            return -1;  /* 串口断开 */
        }

        /* 换行结束 */
        if (c == '\r' || c == '\n') {
            /* 吞掉配对的另一个换行符 */
            struct timeval tv = {0, 100000};
            fd_set rfds; FD_ZERO(&rfds); FD_SET(fd, &rfds);
            if (select(fd + 1, &rfds, NULL, NULL, &tv) > 0) {
                char dummy;
                read(fd, &dummy, 1);
            }
            write(fd, "\r\n", 2);
            break;
        }

        /* 退格 */
        if (c == '\b' && n > 0) {
            write(fd, "\b \b", 3);
            n--;
            continue;
        }
        if ((unsigned char)c == 0x7F && n > 0) {  /* DEL */
            write(fd, "\b \b", 3);
            n--;
            continue;
        }

        /* 忽略控制字符（Tab 保留） */
        if ((unsigned char)c < 0x20 && c != '\t') {
            continue;
        }

        buf[n++] = c;
        write(fd, &c, 1);  /* 回显 */
    }

    buf[n] = '\0';
    return n;
}

/* ================================================================
 * 串口CLI主循环（与 Telnet CLI 完全相同的架构）
 *
 * 流程：
 *   1. 发送欢迎信息（直接写到串口 fd）
 *   2. 读取用户名（通过 UDS 验证）
 *   3. 读取密码（通过 UDS 验证）
 *   4. 命令循环（通过 UDS 执行）
 * ================================================================ */

/* ================================================================
 * 读取一行（无回显，用于密码输入）
 * ================================================================ */
static int read_serial_line_noecho(int fd, char *buf, int max_len)
{
    int n = 0;
    char c;

    while (n < max_len - 1) {
        ssize_t r = read(fd, &c, 1);
        if (r <= 0) return -1;

        if (c == '\r' || c == '\n') {
            struct timeval tv = {0, 100000};
            fd_set rfds; FD_ZERO(&rfds); FD_SET(fd, &rfds);
            if (select(fd + 1, &rfds, NULL, NULL, &tv) > 0) {
                char dummy; read(fd, &dummy, 1);
            }
            write(fd, "\r\n", 2);
            break;
        }
        if (c == '\b' && n > 0) {
            write(fd, "\b \b", 3);
            n--;
            continue;
        }
        if ((unsigned char)c == 0x7F && n > 0) {
            write(fd, "\b \b", 3);
            n--;
            continue;
        }
        if ((unsigned char)c < 0x20 && c != '\t') continue;

        buf[n++] = c;
    }
    buf[n] = '\0';
    return n;
}

/* ================================================================
 * 串口CLI主循环
 *
 * 流程：
 *   1. 显示欢迎画面
 *   2. 登录循环（Username → Password → UDS验证）
 *   3. 命令循环（带 session timeout，10分钟无操作 logout）
 *   4. logout 后回到登录画面，程序常驻
 * ================================================================ */

static void serial_cli_loop(int serial_fd)
{
    xg_cli_context_t *ctx = malloc(sizeof(xg_cli_context_t));
    if (!ctx) return;
    memset(ctx, 0, sizeof(*ctx));
    ctx->type    = CLI_TYPE_SERIAL;
    ctx->fd      = serial_fd;
    ctx->read_fd = serial_fd;
    ctx->mode    = CLI_MODE_USER;
    ctx->priv_level = 0;
    xg_config_load();
    const char *hn = xg_config_get_prompt_name();
    strncpy(ctx->hostname, (hn && hn[0]) ? hn : "Micas", sizeof(ctx->hostname) - 1);
    xg_cli_set_prompt(ctx);

    char welcome[256];
    int wlen = snprintf(welcome, sizeof(welcome),
        "\r\n"
        "OSW-BOX Optical Switch CLI\r\n"
        "Version: " XG1X2_VERSION_STR "\r\n"
        "Type 'help' for commands.\r\n"
        "\r\n");
    write(serial_fd, welcome, wlen);

    /* ---- Recovery 模式检测 ---- */
    int recovery_mode = 0;
    if (access("/tmp/.recovery_mode", F_OK) == 0) {
        recovery_mode = 1;
        unlink("/tmp/.recovery_mode");  /* 只用一次，立即删除 */
        write(serial_fd,
            "%% WARNING: Recovery mode. Full privilege granted.\r\n"
            "%% Use 'username' commands to reset passwords.\r\n\r\n", 56);
        ctx->priv_level = 15;
        strncpy(ctx->cli_user, "recovery", sizeof(ctx->cli_user) - 1);
        xg_cli_set_prompt(ctx);
    }

    time_t last_activity = time(NULL);
    char username[64];
    char password[64];
    int len;

    /* ========================================
     * 登录循环：失败后重新显示 Username:
     * ======================================== */
    while (g_running && !recovery_mode) {
        write(serial_fd, "Username: ", 10);
        memset(username, 0, sizeof(username));
        len = read_serial_line(serial_fd, username, sizeof(username));
        if (len < 0) goto cleanup;

        write(serial_fd, "Password: ", 10);
        memset(password, 0, sizeof(password));
        len = read_serial_line_noecho(serial_fd, password, sizeof(password));
        if (len < 0) goto cleanup;

        /* UDS 验证（和 Telnet 完全相同） */
        int ulen = strlen(username);
        int plen = strlen(password);
        char data[256];
        memcpy(data, username, ulen);
        data[ulen] = '\0';
        memcpy(data + ulen + 1, password, plen);
        data[ulen + 1 + plen] = '\0';

        char rsp[128] = {0};
        uint32_t rlen = sizeof(rsp);
        int r = call_core(XG_CMD_USER_LOGIN, data, ulen + 1 + plen + 1, rsp, rlen);

        if (r == XG_OK && strncmp(rsp, "LOGIN_OK:", 9) == 0) {
            char *p = rsp + 9;
            ctx->priv_level = atoi(p);
            p = strchr(p, ':');
            if (p) {
                p++;
                strncpy(ctx->cli_user, p, sizeof(ctx->cli_user) - 1);
            }
            char ok[128];
            int oklen = snprintf(ok, sizeof(ok),
                "\r\n%% Login successful. Privilege level: %d\r\n\r\n", ctx->priv_level);
            write(serial_fd, ok, oklen);
            last_activity = time(NULL);
            break;  /* 登录成功，进入命令循环 */
        } else {
            write(serial_fd, "\r\n%% Access denied.\r\n\r\n", 23);
        }
    }

    /* ========================================
     * 命令循环（带 session timeout）
     * ======================================== */
    while (g_running) {
        /* 10 分钟无操作 → logout，回到登录画面 */
        if (time(NULL) - last_activity > 600) {
            write(serial_fd, "\r\n%% Session timeout (10 min idle). Goodbye.\r\n\r\n", 47);
            ctx->mode = CLI_MODE_USER;
            ctx->priv_level = 0;
            ctx->cli_user[0] = '\0';
            xg_cli_set_prompt(ctx);
            /* 回到登录画面 */
            goto login_again;
        }

        write(serial_fd, "\r\n", 2);
        write(serial_fd, xg_cli_get_prompt(ctx), strlen(xg_cli_get_prompt(ctx)));

        char line[256] = {0};
        int len = read_serial_line(serial_fd, line, sizeof(line));
        if (len < 0) break;
        if (len == 0) continue;

        last_activity = time(NULL);

        int ret = xg_cli_exec_cmd(ctx, line);
        if (ret < 0) {
            if (ctx->mode == CLI_MODE_USER) {
                ctx->priv_level = 0;
                ctx->cli_user[0] = '\0';
                write(serial_fd, "\r\n%% Logged out.\r\n\r\n", 22);
            login_again:
                /* 回到登录画面，重新显示欢迎信息 */
                write(serial_fd, welcome, wlen);
                while (g_running) {
                    write(serial_fd, "Username: ", 10);
                    memset(username, 0, sizeof(username));
                    len = read_serial_line(serial_fd, username, sizeof(username));
                    if (len < 0) { ret = -1; break; }

                    write(serial_fd, "Password: ", 10);
                    memset(password, 0, sizeof(password));
                    len = read_serial_line_noecho(serial_fd, password, sizeof(password));
                    if (len < 0) { ret = -1; break; }

                    int ulen2 = strlen(username);
                    int plen2 = strlen(password);
                    char data2[256];
                    memcpy(data2, username, ulen2);
                    data2[ulen2] = '\0';
                    memcpy(data2 + ulen2 + 1, password, plen2);
                    data2[ulen2 + 1 + plen2] = '\0';

                    char rsp2[128] = {0};
                    uint32_t rlen2 = sizeof(rsp2);
                    int r2 = call_core(XG_CMD_USER_LOGIN, data2, ulen2 + 1 + plen2 + 1, rsp2, rlen2);

                    if (r2 == XG_OK && strncmp(rsp2, "LOGIN_OK:", 9) == 0) {
                        char *p2 = rsp2 + 9;
                        ctx->priv_level = atoi(p2);
                        p2 = strchr(p2, ':');
                        if (p2) {
                            p2++;
                            strncpy(ctx->cli_user, p2, sizeof(ctx->cli_user) - 1);
                        }
                        write(serial_fd, "\r\n%% Login successful. Privilege level: ", 44);
                        char tmp[16];
                        snprintf(tmp, sizeof(tmp), "%d\r\n\r\n", ctx->priv_level);
                        write(serial_fd, tmp, strlen(tmp));
                        last_activity = time(NULL);
                        break;
                    } else {
                        write(serial_fd, "\r\n%% Access denied.\r\n\r\n", 23);
                    }
                }
                if (ret < 0) break;
                continue;
            }
            break;
        }
    }

cleanup:
    write(serial_fd, "\r\nGoodbye!\r\n", 13);
    xg_cli_deinit(ctx);
    free(ctx);
}

/* ================================================================
 * 主函数
 * ================================================================ */

int main(int argc, char *argv[])
{
    const char *dev = DEFAULT_SERIAL_DEV;
    int baud = DEFAULT_BAUD;

    fprintf(stderr, "[SERIAL] xg1x2_cli_serial starting, dev=%s baud=%d\n", dev, baud);
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    /* 解析参数，优先从命令行指定，其次从配置文件读取 */
    if (argc >= 2) {
        dev = argv[1];
    } else {
        dev = get_serial_dev_from_config();
    }
    if (argc >= 3) {
        baud = atoi(argv[2]);
        if (baud <= 0) baud = DEFAULT_BAUD;
    }

    /* 尝试打开多个可能的串口设备 */
    const char *try_devs[] = { dev, "/dev/ttyAS0", "/dev/ttyS0", NULL };
    int fd = -1;
    char last_err[128] = "";

    for (int i = 0; try_devs[i]; i++) {
        fprintf(stderr, "[SERIAL] trying open(%s)...\n", try_devs[i]);
        fd = open(try_devs[i], O_RDWR | O_NOCTTY);
        if (fd >= 0) {
            dev = try_devs[i];  /* 记录成功打开的设备名 */
            fprintf(stderr, "[SERIAL] opened %s successfully (fd=%d)\n", dev, fd);
            break;
        }
        fprintf(stderr, "[SERIAL] open(%s) failed: %s\n", try_devs[i], strerror(errno));
        snprintf(last_err, sizeof(last_err), "%s", strerror(errno));
    }

    if (fd < 0) {
        fprintf(stderr, "[SERIAL] FATAL: cannot open any serial device: %s\n", last_err);
        return 1;
    }

    /* 配置串口 */
    speed_t baud_rate = parse_baud(baud);
    fprintf(stderr, "[SERIAL] configuring %s at baud=%d...\n", dev, baud);
    int ok = 0;
    for (int retry = 0; retry < 5; retry++) {
        if (setup_serial(fd, baud_rate) == 0) {
            ok = 1;
            fprintf(stderr, "[SERIAL] setup_serial OK on try %d\n", retry+1);
            break;
        }
        fprintf(stderr, "[SERIAL] setup_serial retry %d failed\n", retry+1);
        usleep(500000);
    }

    if (!ok) {
        close(fd);
        fprintf(stderr, "[SERIAL] FATAL: setup_serial failed after 5 retries on %s\n", dev);
        return 1;
    }

    /* 串口就绪，写确认到串口（让 MobaXterm 能看到） */
    usleep(200000);
    char confirm[128];
    int clen = snprintf(confirm, sizeof(confirm),
        "\r\n[SERIAL OK] device=%s baud=%d\r\n", dev, baud);
    write(fd, confirm, clen);
    fprintf(stderr, "[SERIAL] wrote confirm to serial, entering loop\n");

    /* 进入主循环 */
    serial_cli_loop(fd);

    close(fd);
    return 0;
}
