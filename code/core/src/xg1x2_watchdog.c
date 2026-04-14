/**
 * @file xg1x2_watchdog.c
 * @brief 看门狗驱动实现（独立喂狗线程）
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <sys/ioctl.h>
#include <linux/watchdog.h>
#include "../inc/xg1x2_watchdog.h"
#include "../inc/xg1x2_common.h"

#define WDOG_DEV   "/dev/watchdog"
#define FEED_INTERVAL  1   /* 喂狗间隔（秒），必须小于 WDT 超时 */

#ifndef WDIOC_SETTIMEOUT
#define WDIOC_SETTIMEOUT _IOWR('W', 6, int)
#endif

#define WDIOS_DISABLECARD     0x0001  /* Turn off the watchdog timer */
#define WDIOS_ENABLECARD      0x0002  /* Turn on the watchdog timer */
#define WDIOS_TEMPPANIC       0x0004  /* Kernel panic on temperature trip */

static int          g_wdog_fd = -1;       /* 看门狗设备 fd */
static pthread_t    g_feed_thread;        /* 喂狗线程 */
static volatile int g_feed_running = 0;   /* 喂狗线程运行标志 */
static pthread_mutex_t g_wdog_mutex = PTHREAD_MUTEX_INITIALIZER;


/* 外部变量（由 core 提供） */
extern volatile int g_running;

/**
 * @brief 喂狗线程：定期喂狗，不依赖任何业务逻辑
 */
static void* feed_thread(void *arg)
{
    (void)arg;
    printf("[Watchdog] Feed thread started (interval=%ds)\n", FEED_INTERVAL);

    while (g_feed_running) {
        sleep(FEED_INTERVAL);

        if (!g_feed_running) break;

        pthread_mutex_lock(&g_wdog_mutex);
        if (g_wdog_fd >= 0) {
            /* 写 1 字节空字符喂狗 */
            if (write(g_wdog_fd, "\0", 1) != 1) {
                //fprintf(stderr, "[Watchdog] Feed failed: %s\n", strerror(errno));
            }
        }
        pthread_mutex_unlock(&g_wdog_mutex);
    }

    printf("[Watchdog] Feed thread stopped\n");
    return NULL;
}

/**
 * @brief 手动喂狗（供外部调用）
 */
void xg_watchdog_feed(void)
{
    pthread_mutex_lock(&g_wdog_mutex);
    if (g_wdog_fd >= 0) {
        if (write(g_wdog_fd, "\0", 1) != 1) {
            fprintf(stderr, "[Watchdog] Feed failed: %s\n", strerror(errno));
        }
    }
    pthread_mutex_unlock(&g_wdog_mutex);
}

/**
 * @brief 初始化看门狗
 * @param timeout 超时时间（秒）
 * @return 0成功，-1失败
 */
int xg_watchdog_init(int timeout)
{
    pthread_mutex_lock(&g_wdog_mutex);

    /* 打开看门狗设备 */
    g_wdog_fd = open(WDOG_DEV, O_RDWR);
    if (g_wdog_fd < 0) {
        fprintf(stderr, "[Watchdog] Cannot open %s: %s\n", WDOG_DEV, strerror(errno));
        pthread_mutex_unlock(&g_wdog_mutex);
        return -1;
    }
    printf("[Watchdog] Opened %s (fd=%d)\n", WDOG_DEV, g_wdog_fd);

    /* 设置超时时间 */
    int t = timeout;
    if (ioctl(g_wdog_fd, WDIOC_SETTIMEOUT, &t) < 0) {
        fprintf(stderr, "[Watchdog] Cannot set timeout: %s\n", strerror(errno));
        /* 不致命，继续 */
    } else {
        printf("[Watchdog] Timeout set to %ds\n", t);
    }

    /* 注册 atexit 兜底（进程正常退出时自动关闭） */
    atexit(xg_watchdog_close);

    /* 启动喂狗线程 */
    g_feed_running = 1;
    /* 设置 SCHED_FIFO 实时调度，高优先级 */
    pthread_attr_t attr;
    struct sched_param sp;
    pthread_attr_init(&attr);
    pthread_attr_setschedpolicy(&attr, SCHED_FIFO);
    sp.sched_priority = 50;
    pthread_attr_setschedparam(&attr, &sp);
    pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    if (pthread_create(&g_feed_thread, &attr, feed_thread, NULL) != 0) {
        fprintf(stderr, "[Watchdog] pthread_create failed: %s\n", strerror(errno));
        close(g_wdog_fd);
        g_wdog_fd = -1;
        pthread_mutex_unlock(&g_wdog_mutex);
        return -1;
    }

    pthread_mutex_unlock(&g_wdog_mutex);
    return 0;
}

/**
 * @brief 关闭看门狗（正常退出时调用）
 * 写魔数 'V' 通知 WDT 驱动进入 disarm 状态，
 * 避免正常退出时触发系统复位
 */
void xg_watchdog_close(void)
{
    int disable = WDIOS_DISABLECARD;
    pthread_mutex_lock(&g_wdog_mutex);

    /* 停止喂狗线程 */
    g_feed_running = 0;

    if (g_wdog_fd >= 0) {
        /* 写 'V' 魔数 disarm（部分驱动支持） */
        write(g_wdog_fd, "V", 1);

        // 尝试通过ioctl禁用看门狗
        ioctl(g_wdog_fd, WDIOC_SETOPTIONS, &disable);      

        /* 关闭设备 */
        close(g_wdog_fd);
        g_wdog_fd = -1;
        printf("[Watchdog] Closed\n");
    }

    pthread_mutex_unlock(&g_wdog_mutex);
}
