/**
 * @file xg1x2_cli_net.c
 * @brief 网络CLI程序 - Telnet服务器
 *
 * Telnet 协议处理统一在 cli/common/xg1x2_cli.c 的 telnet_* 函数中。
 * 本文件只负责 Telnet 服务器的业务逻辑。
 *
 * 设计原则：
 *   - 连接建立后立即协商进入"服务器回显 + SGA"模式
 *   - 所有输入由 telnet_read_line() 统一处理（echo_on 参数控制回显）
 *   - 不再依赖客户端本地回显，兼容所有 Telnet 客户端
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <errno.h>
#include <signal.h>
#include <ctype.h>
#include <sys/select.h>

#include "xg1x2_cli.h"
#include "../../core/inc/xg1x2_common.h"
#include "../../core/inc/xg1x2_config.h"

#define DEFAULT_PORT  23

static volatile int g_running = 1;

static void signal_handler(int signo)
{
    (void)signo;
    g_running = 0;
}

/* ================================================================
 * Telnet 客户端处理线程
 * ================================================================ */

static void* client_handler(void *arg)
{
    int client_fd = *(int*)arg;
    free(arg);

    /* 每连接分配独立 ctx */
    xg_cli_context_t *ctx = malloc(sizeof(xg_cli_context_t));
    if (!ctx) {
        close(client_fd);
        return NULL;
    }
    memset(ctx, 0, sizeof(*ctx));
    ctx->type     = CLI_TYPE_NET;
    ctx->fd       = client_fd;
    ctx->read_fd  = client_fd;
    ctx->mode     = CLI_MODE_USER;
    ctx->priv_level = 0;
    xg_config_load();  /* 加载配置文件 */
    const char *hn = xg_config_get_prompt_name();
    strncpy(ctx->hostname, (hn && hn[0]) ? hn : "Micas", sizeof(ctx->hostname) - 1);
    strncpy(ctx->cli_user, "operator", sizeof(ctx->cli_user) - 1);
    xg_cli_set_prompt(ctx);

    /* ---- 连接建立后立即协商：进入"服务器回显 + SGA"模式 ---- */
    telnet_negotiate_start(client_fd);

    /* 欢迎信息 */
    char welcome[256];
    int wlen = snprintf(welcome, sizeof(welcome),
        "\r\n"
        "OSW-BOX Optical Switch CLI\r\n"
        "Version: " XG1X2_VERSION_STR "\r\n"
        "Type 'help' for commands.\r\n"
        "\r\n");
    send(client_fd, welcome, wlen, MSG_NOSIGNAL);

    /* ---- 读用户名（服务器回显） ---- */
    send(client_fd, "Username: ", 10, MSG_NOSIGNAL);
    char username[64] = {0};
    char password[64] = {0};
    char line_buf[256] = {0};

    int len = telnet_read_line(client_fd, username, sizeof(username), 1);
    if (len <= 0) {
        free(ctx);
        close(client_fd);
        return NULL;
    }
    send(client_fd, "\r\n", 2, MSG_NOSIGNAL); /* 补行结束 */

    /* ---- 读密码（不回显） ---- */
    send(client_fd, "Password: ", 10, MSG_NOSIGNAL);
    memset(password, 0, sizeof(password));
    len = telnet_read_line(client_fd, password, sizeof(password), 0);
    if (len <= 0) {
        free(ctx);
        close(client_fd);
        return NULL;
    }
    send(client_fd, "\r\n", 2, MSG_NOSIGNAL); /* 密码结束换行 */

    /* ---- UDS 验证 ---- */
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
        send(client_fd, ok, oklen, MSG_NOSIGNAL);
    } else {
        send(client_fd, "\r\n%% Access denied.\r\n\r\n", 26, MSG_NOSIGNAL);
        free(ctx);
        close(client_fd);
        return NULL;
    }

    /* ---- 命令循环（服务器回显） ---- */
    while (g_running) {
        send(client_fd, "\r\n", 2, MSG_NOSIGNAL);
        send(client_fd, xg_cli_get_prompt(ctx), strlen(xg_cli_get_prompt(ctx)), MSG_NOSIGNAL);

        memset(line_buf, 0, sizeof(line_buf));
        len = telnet_read_line(client_fd, line_buf, sizeof(line_buf), 1);
        if (len < 0) break;
        if (len == 0) continue;

        int ret = xg_cli_exec_cmd(ctx, line_buf);
        if (ret < 0) break;
    }

    xg_cli_deinit(ctx);
    close(client_fd);
    free(ctx);
    return NULL;
}

/* ================================================================
 * Shell 模式（SSH / 手动 --shell）
 * ================================================================ */

static void shell_mode(void)
{
    xg_cli_context_t ctx;
    xg_config_load();
    xg_cli_init(&ctx, CLI_TYPE_NET, STDIN_FILENO);

    const char *hn = xg_config_get_prompt_name();
    if (hn && hn[0]) {
        strncpy(ctx.hostname, hn, sizeof(ctx.hostname) - 1);
        xg_cli_set_prompt(&ctx);
    }

    printf("\r\nOSW-BOX Optical Switch CLI\r\n");
    printf("Version: " XG1X2_VERSION_STR "\r\n");
    printf("Type 'help' for commands. Type 'exit' to quit.\r\n\r\n");

    /* === SSH 登录流程（参考 client_handler，与 Telnet 行为一致）=== */
    char username[64] = {0};
    char password[64] = {0};

    /* 读用户名（TTY 回显） */
    printf("Username: ");
    fflush(stdout);
    if (fgets(username, sizeof(username), stdin) == NULL) {
        xg_cli_deinit(&ctx);
        return;
    }
    username[strcspn(username, "\r\n")] = '\0';
    printf("\r\n");

    /* 读密码（TTY 无回显） */
    printf("Password: ");
    fflush(stdout);
    if (cli_read_line_noecho(STDIN_FILENO, password, sizeof(password)) <= 0) {
        memset(password, 0, sizeof(password));
        xg_cli_deinit(&ctx);
        return;
    }
    printf("\r\n");

    /* UDS 验证 */
    int ulen = strlen(username);
    int plen = strlen(password);
    char data[256];
    memcpy(data, username, ulen);
    data[ulen] = '\0';
    memcpy(data + ulen + 1, password, plen);
    data[ulen + 1 + plen] = '\0';

    char rsp[128] = {0};
    uint32_t rlen = sizeof(rsp);
    int login_ret = call_core(XG_CMD_USER_LOGIN, data, ulen + 1 + plen + 1, rsp, rlen);

    memset(password, 0, sizeof(password));  /* 及时清零 */

    if (login_ret == XG_OK && strncmp(rsp, "LOGIN_OK:", 9) == 0) {
        /* 解析权限和用户名 */
        char *p = rsp + 9;
        ctx.priv_level = atoi(p);
        p = strchr(p, ':');
        if (p) {
            p++;
            strncpy(ctx.cli_user, p, sizeof(ctx.cli_user) - 1);
        }
        xg_cli_set_prompt(&ctx);
        printf("%% Login successful. Privilege level: %d\r\n\r\n", ctx.priv_level);
    } else {
        printf("\r\n%% Access denied.\r\n");
        xg_cli_deinit(&ctx);
        return;
    }
    /* === 登录流程结束 === */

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

/* ================================================================
 * 配置文件读取
 * ================================================================ */

static int read_telnet_enabled(void)
{
    FILE *fp = fopen(XG1X2_CONFIG_FILE, "r");
    if (!fp) return -1;

    char buf[512];
    while (fgets(buf, sizeof(buf), fp)) {
        char *p = strstr(buf, "\"telnet_enabled\"");
        if (!p) continue;
        p = strchr(p, ':');
        if (!p) continue;
        p++;
        while (*p == ' ' || *p == '\t') p++;
        if (strncmp(p, "true", 4) == 0 || strncmp(p, "1", 1) == 0) {
            fclose(fp); return 1;
        }
        if (strncmp(p, "false", 5) == 0 || strncmp(p, "0", 1) == 0) {
            fclose(fp); return 0;
        }
    }
    fclose(fp);
    return -1;
}

/* ================================================================
 * 主函数
 * ================================================================ */

int main(int argc, char *argv[])
{
    int port = DEFAULT_PORT;
    int shell = 0;
    int telnet_disabled = 0;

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

    /* -s: SSH ForceCommand 模式，直接进 shell_mode()
     *    跳过后台 daemon 逻辑，避免 fork+exit 导致 SSH 连接断开 */
    if (shell) {
        shell_mode();
        return 0;
    }

    /* 无 -s 时：交互终端(物理终端) 用 shell_mode()，否则进 Telnet daemon */
    if (isatty(STDIN_FILENO)) {
        shell_mode();
        return 0;
    }

    if (!telnet_disabled) {
        int cfg = read_telnet_enabled();
        if (cfg == 0) telnet_disabled = 1;
    }

    if (telnet_disabled) {
        printf("[cli_net] Telnet is disabled. Exiting.\n");
        return 0;
    }

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("socket"); return 1;
    }

    int opt = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind"); close(sockfd); return 1;
    }

    if (listen(sockfd, 10) < 0) {
        perror("listen"); close(sockfd); return 1;
    }

    printf("Network CLI listening on port %d\n", port);

    while (g_running) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(sockfd, (struct sockaddr*)&client_addr, &client_len);
        if (client_fd < 0) {
            if (errno == EINTR) continue;
            perror("accept"); break;
        }

        printf("Client connected: %s:%d\n",
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        int *pclient = malloc(sizeof(int));
        if (!pclient) {
            close(client_fd); continue;
        }
        *pclient = client_fd;

        pthread_t tid;
        if (pthread_create(&tid, NULL, client_handler, pclient) != 0) {
            free(pclient); close(client_fd);
        } else {
            pthread_detach(tid);
        }
    }

    close(sockfd);
    return 0;
}
