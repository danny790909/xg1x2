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
#include <pthread.h>
#include <syslog.h>
#include <sys/stat.h>

#include "xg1x2_log.h"

/* 简单的错误码定义，避免与common.h冲突 */
#define LOG_OK          0
#define LOG_RET_ERR     -1
#define LOG_ERR_INVALID_PARAM -2

/* 日志文件路径（使用 UDISK 持久存储，掉电不丢）*/
#define LOG_FILE_PATH    "/mnt/UDISK/xg1x2/log/xg1x2.log"
#define LOG_DIR_PATH     "/mnt/UDISK/xg1x2/log"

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
