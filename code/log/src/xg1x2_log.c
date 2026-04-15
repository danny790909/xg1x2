/**
 * @file xg1x2_log.c
 * @brief 日志管理实现 - 基于rsyslog
 */

#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <time.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <syslog.h>
#include <sys/stat.h>

#include "xg1x2_log.h"
#include "../../core/inc/xg1x2_config.h"

/* 简单的错误码定义，避免与common.h冲突 */
#define LOG_OK          0
#define LOG_RET_ERR     -1
#define LOG_ERR_INVALID_PARAM -2

/* 日志文件路径（使用 UDISK 持久存储，掉电不丢）*/
#define LOG_FILE_PATH    "/mnt/UDISK/xg1x2/log/xg1x2.log"
#define LOG_DIR_PATH     "/mnt/UDISK/xg1x2/log"

/* 全局配置 */
static struct {
    char syslog_addr[MAX_SYSLOG_TARGETS][64];  /* "IP:PORT" 格式（用于写文件）*/
    char syslog_ip[MAX_SYSLOG_TARGETS][32];   /* 纯 IP 地址（用于 UDP 发送）*/
    int  syslog_port[MAX_SYSLOG_TARGETS];     /* 端口 */
    int  syslog_sock[MAX_SYSLOG_TARGETS];      /* UDP socket 句柄，-1=无效 */
    int  syslog_count;
    int  enabled;
    pthread_mutex_t mutex;
} g_log_config = {
    .enabled = 1,
    .syslog_count = 0,
    .syslog_sock = { -1, -1, -1, -1, -1, -1 },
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
    long _msec = tv.tv_usec / 1000;
    snprintf(buf, len, "%04d-%02d-%02d %02d:%02d:%02d.%03ld",
             tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday,
             tm->tm_hour, tm->tm_min, tm->tm_sec,
             _msec);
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
    if (mkdir(LOG_DIR_PATH, 0755) != 0 && errno != EEXIST) {
        /* 静默失败，不影响主流程 */
    }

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
 * @brief 直接通过 UDP 发送日志到 syslog 服务器（不走系统 syslog）
 */
static void send_syslog(int level, int source, const char *msg)
{

    printf("[Log] send_syslog count=%d，level=%d \n", g_log_config.syslog_count, level);
    if (g_log_config.syslog_count == 0) {
        return;
    }

    /* 构造 RFC 3164 格式消息
     * 格式: <priority>timestamp hostname app[pid]: [source] msg
     * priority = facility * 8 + level, facility=LOCAL0=16
     */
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

    int priority = (16 * 8) + syslog_level; /* LOCAL0 + level */

    char timestamp[32];
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    strftime(timestamp, sizeof(timestamp), "%b %e %H:%M:%S", tm_info);

    char syslog_msg[1400];
    int len = snprintf(syslog_msg, sizeof(syslog_msg),
                       "<%d>%s XG1X2 XG1X2[%d]: [%s] %s",
                       priority, timestamp, getpid(),
                       source_str[(source % 6)], msg);

    /* 发送到每个已配置的服务器 */
    for (int i = 0; i < g_log_config.syslog_count; i++) {
        printf("[Log] syslog_sock %d: %s:%d, len=%d, sock=%d\n",
                    i + 1, g_log_config.syslog_ip[i],
                    g_log_config.syslog_port[i], len, g_log_config.syslog_sock[i]);

        if (g_log_config.syslog_sock[i] < 0 || !g_log_config.syslog_ip[i][0]) {
            printf("[Log] syslog_sock or syslog_ip err continue \n");
            continue;
        }

        struct sockaddr_in dest;
        memset(&dest, 0, sizeof(dest));
        dest.sin_family = AF_INET;
        dest.sin_port = htons(g_log_config.syslog_port[i]);

        if (inet_pton(AF_INET, g_log_config.syslog_ip[i], &dest.sin_addr) != 1) {
            printf("[Log] inet_pton continue \n");
            continue;
        }
    
        
        ssize_t ret = sendto(g_log_config.syslog_sock[i], syslog_msg, len, 0,
                (struct sockaddr *)&dest, sizeof(dest));
        if (ret < 0) {
            printf("[Log] sendto failed: %s\n", strerror(errno));
        }
        else {
            printf("[Log] sendto ok(size=%zd)\n", ret);
        }                
    }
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
    if (mkdir(LOG_DIR_PATH, 0755) != 0 && errno != EEXIST) {
        fprintf(stderr, "[Log] Warning: failed to create log dir %s: %s\n",
                LOG_DIR_PATH, strerror(errno));
    }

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

    /* 关闭所有 UDP socket */
    pthread_mutex_lock(&g_log_config.mutex);
    for (int i = 0; i < MAX_SYSLOG_TARGETS; i++) {
        if (g_log_config.syslog_sock[i] >= 0) {
            close(g_log_config.syslog_sock[i]);
            g_log_config.syslog_sock[i] = -1;
        }
    }
    pthread_mutex_unlock(&g_log_config.mutex);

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
int xg_log_config_syslog(int idx, const char *addr_port, int port)
{
    if (idx < 0 || idx >= MAX_SYSLOG_TARGETS) {
        return LOG_ERR_INVALID_PARAM;
    }

    pthread_mutex_lock(&g_log_config.mutex);

    /* 关闭旧的 socket */
    if (g_log_config.syslog_sock[idx] >= 0) {
        close(g_log_config.syslog_sock[idx]);
        g_log_config.syslog_sock[idx] = -1;
        g_log_config.syslog_ip[idx][0] = '\0';
    }

    if (addr_port && addr_port[0]) {
        /* 保存 "IP:PORT" 格式 */
        snprintf(g_log_config.syslog_addr[idx], sizeof(g_log_config.syslog_addr[idx]),
                 "%s", addr_port);

        /* 解析出纯 IP（addr_port 可能已带端口，如 "192.168.1.93:516"）*/
        char ip_str[32] = {0};
        snprintf(ip_str, sizeof(ip_str), "%s", addr_port);
        char *colon = strchr(ip_str, ':');
        if (colon) *colon = '\0';
        snprintf(g_log_config.syslog_ip[idx], sizeof(g_log_config.syslog_ip[idx]), "%s", ip_str);
        g_log_config.syslog_port[idx] = port;

        /* 创建新的 UDP socket */
        int sock = socket(AF_INET, SOCK_DGRAM, 0);
        if (sock >= 0) {
            g_log_config.syslog_sock[idx] = sock;
        }

        if (idx >= g_log_config.syslog_count) {
            g_log_config.syslog_count = idx + 1;
        }
    } else {
        /* 清空配置 */
        g_log_config.syslog_addr[idx][0] = '\0';
        g_log_config.syslog_ip[idx][0] = '\0';
        g_log_config.syslog_port[idx] = 0;

        /* 重新计算 syslog_count（最高有效索引+1）*/
        int max_valid = -1;
        for (int i = MAX_SYSLOG_TARGETS - 1; i >= 0; i--) {
            if (g_log_config.syslog_ip[i][0]) {
                max_valid = i;
                break;
            }
        }
        g_log_config.syslog_count = (max_valid >= 0) ? (max_valid + 1) : 0;
    }

    pthread_mutex_unlock(&g_log_config.mutex);

    if (addr_port && addr_port[0]) {
        /* msg 用纯 IP，不要用 addr_port（addr_port 可能已带端口，会重复）*/
        xg_log(LOG_INFO, LOG_SRC_CONFIG, "Syslog target %d: %s:%d", idx + 1,
                g_log_config.syslog_ip[idx], port);
    } else {
        xg_log(LOG_INFO, LOG_SRC_CONFIG, "Syslog target %d cleared", idx + 1);
    }

    return LOG_OK;
}

/**
 * @brief 从 g_config 重新加载所有 syslog 服务器到 g_log_config
 * core 启动时，在 xg_config_load() 之后调用
 */
void xg_log_reload_syslog(void)
{
    pthread_mutex_lock(&g_log_config.mutex);
    g_log_config.syslog_count = 0;

    for (int i = 0; i < MAX_SYSLOG_TARGETS; i++) {
        if (g_config.syslog_addr[i][0]) {
            /* 保存 "IP:PORT" 格式 */
            snprintf(g_log_config.syslog_addr[i],
                     sizeof(g_log_config.syslog_addr[i]),
                     "%s", g_config.syslog_addr[i]);

            /* 解析出纯 IP 和端口 */
            char ip_str[32] = {0};
            snprintf(ip_str, sizeof(ip_str), "%s", g_config.syslog_addr[i]);
            char *colon = strchr(ip_str, ':');
            if (colon) {
                *colon = '\0';
                int port = atoi(colon + 1);
                if (port <= 0) port = g_config.syslog_port > 0 ? g_config.syslog_port : 514;
                g_log_config.syslog_port[i] = port;
            } else {
                g_log_config.syslog_port[i] = g_config.syslog_port > 0 ? g_config.syslog_port : 514;
            }
            snprintf(g_log_config.syslog_ip[i], sizeof(g_log_config.syslog_ip[i]), "%s", ip_str);

            /* 创建 UDP socket */
            if (g_log_config.syslog_sock[i] >= 0) {
                close(g_log_config.syslog_sock[i]);
                g_log_config.syslog_sock[i] = -1;
            }
            g_log_config.syslog_sock[i] = socket(AF_INET, SOCK_DGRAM, 0);

            g_log_config.syslog_count = i + 1;
        }
    }

    pthread_mutex_unlock(&g_log_config.mutex);

    printf("[Log] Reloaded %d syslog target(s) from config\n", g_log_config.syslog_count);
    for (int i = 0; i < g_log_config.syslog_count; i++) {
        printf("[Log]   Target %d: %s:%d, sock=%d\n",
                i + 1, g_log_config.syslog_ip[i],
                g_log_config.syslog_port[i], g_log_config.syslog_sock[i]);
    }
}

/**
 * @brief 获取日志
 * @param buf 输出缓冲区
 * @param max_len 缓冲区最大长度
 * @param lines 要显示的行数（从最新开始）
 * @param page 页码（1-based，1=最新页，每页10行）
 */
int xg_log_get(const char *filepath, char *buf, int max_len, int page)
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
    fp = fopen(filepath, "r");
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

    /* 计算该页应显示的日志索引范围（文件按时间正序，最新在末尾） */
    /* Page 1 = 最新 10 条，Page 2 = 次新 10 条，依此类推 */
    int page_end   = total_lines - (page - 1) * LOG_PAGE_SIZE;  // 该页最后一条（不含）
    int page_start = total_lines - page * LOG_PAGE_SIZE;          // 该页第一条（不含）
    if (page_start < 0) page_start = 0;
    if (page_end > total_lines) page_end = total_lines;
    if (page_start >= page_end) {
        snprintf(buf, max_len, "No log content for page %d.\r\n", page);
        return LOG_OK;
    }

    /* 从最新往回遍历：倒序输出（Page 1 显示最新） */
    for (int i = page_end - 1; i >= page_start; i--) {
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
