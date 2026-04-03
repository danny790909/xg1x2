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
#include "xg1x2_log.h"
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
    [IDX_PD20] = { GPIO_PD20, 1 },   /* 输出：1路灯 */
    [IDX_PD21] = { GPIO_PD21, 1 },   /* 输出：2路灯 */
    [IDX_PD22] = { GPIO_PD22, 1 },   /* 输出：系统运行灯 */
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
    int r = sysfs_write(SYSFS_EXPORT, buf);
    if (r == 0) usleep(200000); /* 等待 udev 创建节点 */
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

    /* 设置方向后，立即读取光电开关状态，根据实际位置设置 PD2/PD3
     * 避免 Linux sysfs 默认值(0) 导致继电器乱跳到 port 1
     * 注意：xg_gpio_switch_read() 也会更新 PD20/PD21/PD22，LED 初始状态一并处理 */
    xg_switch_state_t st;

    
 //   if (xg_gpio_switch_read(&st) == XG_OK) {
 //       /* 根据光电开关实际读到的位置，强制让 PD2/PD3 匹配
 //        * 光路1: PD2=0, PD3=1
 //        * 光路2: PD2=1, PD3=0
 //        * 异常:  保持 PD2=0, PD3=0，但记录错误 */
 //       if (st.port == XG_SWITCH_PORT_1) {
 //           gpio_set_value(GPIO_PD2, 0);
 //           gpio_set_value(GPIO_PD3, 1);
 //           printf("[GPIO] Optical switch init: port 1 (PD2=0 PD3=1)\n");
 //       } else if (st.port == XG_SWITCH_PORT_2) {
 //           gpio_set_value(GPIO_PD2, 1);
 //           gpio_set_value(GPIO_PD3, 0);
 //           printf("[GPIO] Optical switch init: port 2 (PD2=1 PD3=0)\n");
 //       } else {
 //           gpio_set_value(GPIO_PD2, 0);
 //           gpio_set_value(GPIO_PD3, 0);
 //           printf("[GPIO] Optical switch init: UNKNOWN (PD0=%d PD1=%d)\n",
 //                  st.pd0_val, st.pd1_val);
 //       }
 //       /* PD20/PD21 已由 xg_gpio_switch_read() 设置，此处不再重复设置 */
 //   } else {
 //       /* 读取失败：保守处理，设为 port 1 */
 //       gpio_set_value(GPIO_PD2, 0);
 //       gpio_set_value(GPIO_PD3, 1);
 //       printf("[GPIO] Optical switch init: read failed, default to port 1\n");
 //   }
    
    /* PD22 由呼吸灯线程控制，初始设为低（亮）*/
    gpio_set_value(GPIO_PD22, 0);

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

    /* LED 输出跟随光电开关状态（低亮，即输出 0 时 LED 亮）
     * PD0=0(光路1) → PD20=1(1路灯亮)，PD0=1 → PD20=0(1路灯灭)
     * PD1=0(光路2) → PD21=1(2路灯亮)，PD1=1 → PD21=0(2路灯灭)
     */
    int pd20 = (pd0 == 0) ? 1 : 0;  /* PD20 跟随 PD0 的翻转 */
    int pd21 = (pd1 == 0) ? 1 : 0;  /* PD21 跟随 PD1 的翻转 */

    state->pd20_val = pd20;  /* PD20 = 1路指示灯 */
    state->pd21_val = pd21;  /* PD21 = 2路指示灯 */
    state->pd22_val = gpio_get_value(GPIO_PD22); /* PD22 = 呼吸灯 */

    /* 更新 LED 输出 */
    gpio_set_value(GPIO_PD20, pd20);
    gpio_set_value(GPIO_PD21, pd21);

    return XG_OK;
}

/* 执行光路切换 */
int xg_gpio_switch_set(int port)
{
    if (port != 1 && port != 2) return XG_ERR_INVALID_PARAM;

    if (port == 1) {
        gpio_set_value(GPIO_PD2, 0);
        gpio_set_value(GPIO_PD3, 1);
    } else {
        gpio_set_value(GPIO_PD2, 1);
        gpio_set_value(GPIO_PD3, 0);
    }

    /* 切换后短暂延迟让继电器稳定 */
    usleep(100000); /* 100ms */

    /* 读取光电开关实际状态，并更新 LED 指示灯 */
    int pd0 = gpio_get_value(GPIO_PD0);
    int pd1 = gpio_get_value(GPIO_PD1);
    int pd20 = (pd0 == 0) ? 1 : 0;  /* PD20 = PD0 翻转，低亮 */
    int pd21 = (pd1 == 0) ? 1 : 0;  /* PD21 = PD1 翻转，低亮 */
    gpio_set_value(GPIO_PD20, pd20);
    gpio_set_value(GPIO_PD21, pd21);


    return XG_OK;
}

/* 系统运行灯 */
int xg_gpio_power_led_set(int status)
{
    return gpio_set_value(GPIO_PD22, status == XG_GPIO_LED_ON ? 0 : 1);
}

int xg_gpio_power_led_get(void)
{
    int v = gpio_get_value(GPIO_PD22);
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
    state->pd20_val = g_sim.pd20;  /* 1路指示灯 */
    state->pd21_val = g_sim.pd21;  /* 2路指示灯 */
    state->pd22_val = g_sim.pd22;  /* 呼吸灯 */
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
        /* 模拟光电开关反馈：PD0=0 + PD1=1 = 光路1 */
        g_sim.pd0 = 0;
        g_sim.pd1 = 1;
        /* LED 跟随光电开关状态（低亮）：PD0翻转→PD20，PD1翻转→PD21 */
        g_sim.pd20 = 1;  /* PD0=0 → PD20=1 → 1路灯亮 */
        g_sim.pd21 = 0;  /* PD1=1 → PD21=0 → 2路灯灭 */
    } else {
        g_sim.pd2 = 1;
        g_sim.pd3 = 0;
        /* 模拟光电开关反馈：PD0=1 + PD1=0 = 光路2 */
        g_sim.pd0 = 1;
        g_sim.pd1 = 0;
        /* LED 跟随光电开关状态（低亮）：PD0翻转→PD20，PD1翻转→PD21 */
        g_sim.pd20 = 0;  /* PD0=1 → PD20=0 → 1路灯灭 */
        g_sim.pd21 = 1;  /* PD1=0 → PD21=1 → 2路灯亮 */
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
