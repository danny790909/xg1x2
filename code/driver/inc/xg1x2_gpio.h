#ifndef __XG1X2_GPIO_H__
#define __XG1X2_GPIO_H__

#include <stdint.h>

/* ============================================
 * 引脚索引和数量
 * ============================================ */
#define GPIO_PIN_COUNT  7

#define IDX_PD0   0
#define IDX_PD1   1
#define IDX_PD2   2
#define IDX_PD3   3
#define IDX_PD20  4
#define IDX_PD21  5
#define IDX_PD22  6

/* ============================================
 * LED 状态
 * ============================================ */
#define XG_GPIO_LED_ON   1
#define XG_GPIO_LED_OFF  0

/* ============================================
 * 光电开关端口状态
 * ============================================ */
#define XG_SWITCH_PORT_UNKNOWN  0
#define XG_SWITCH_PORT_1        1
#define XG_SWITCH_PORT_2        2

#define XG_SWITCH_OK   0
#define XG_SWITCH_ERR  (-1)

typedef struct {
    int port;           /* XG_SWITCH_PORT_* */
    int status;         /* XG_SWITCH_OK / XG_SWITCH_ERR */
    int pd0_val;       /* PD0 原始值 */
    int pd1_val;        /* PD1 原始值 */
    int pd20_val;       /* PD20 原始值（1路指示灯）*/
    int pd21_val;       /* PD21 原始值（2路指示灯）*/
    int pd22_val;       /* PD22 原始值（呼吸灯）*/
    int switch_count;   /* 切换次数 */
    long last_switch_time; /* 上次切换时间 */
} xg_switch_state_t;

/* ================================================================
 * GPIO 引脚定义（基于同事实测结果，2026-03-27）
 *
 * 输入引脚（光电开关，只读）：
 *   PD0=96：光路状态检测
 *     - PD0=0, PD1=1 → 光路1（有效）
 *     - PD0=1, PD1=0 → 光路2（有效）
 *     - PD0=0, PD1=0 → 开关异常
 *     - PD0=1, PD1=1 → 开关异常
 *
 * 输出引脚（控制切换和指示灯）：
 *   PD2=98, PD3=99：光路切换控制
 *     - PD2=0, PD3=1 → 切换到1路
 *     - PD2=1, PD3=0 → 切换到2路
 *
 *   PD20=116：1路指示灯（跟随PD0翻转，低电平=亮）
 *   PD21=117：2路指示灯（跟随PD1翻转，低电平=亮）
 *   PD22=118：系统运行指示灯（呼吸灯，1Hz 闪烁）
 *
 * 注意：低电平点亮 LED，即输出 0 时 LED 亮。
 * ================================================================ */

/* ---- 输入引脚（只读）---- */
#define GPIO_PD0 96  /* 输入：光电开关1（PD0=0+PD1=1→1路有效） */
#define GPIO_PD1 97  /* 输入：光电开关2（PD0=1+PD1=0→2路有效） */

/* ---- 输出引脚（只写）---- */
#define GPIO_PD2  98  /* 输出：切换光路1（PD2=0,PD3=1→切到1路） */
#define GPIO_PD3  99  /* 输出：切换光路2（PD2=1,PD3=0→切到2路） */
#define GPIO_PD20 116 /* 输出：1路指示灯（低=亮，跟随PD0翻转） */
#define GPIO_PD21 117 /* 输出：2路指示灯（低=亮，跟随PD1翻转） */
#define GPIO_PD22 118 /* 输出：系统运行指示灯（呼吸灯，1Hz） */

/* 兼容旧代码 */
#define GPIO_SWITCH1  GPIO_PD0
#define GPIO_SWITCH2  GPIO_PD1
#define GPIO_LED1     GPIO_PD20  /* 1路指示灯 */
#define GPIO_LED2     GPIO_PD21  /* 2路指示灯 */

/* ================================================================
 * GPIO 驱动接口（x86 模拟 + ARM sysfs）
 * ================================================================ */

/* 驱动初始化（export 引脚、设方向、初始值） */
int xg_gpio_init(void);

/* 驱动退出（取消 export） */
void xg_gpio_cleanup(void);

/* 读取光电开关状态（返回 0/1/2/0=异常） */
int xg_gpio_switch_get(void);

/* 读取当前光电开关状态到结构体 */
int xg_gpio_switch_read(xg_switch_state_t *state);

/* 切换光路（1 或 2） */
int xg_gpio_switch_set(int port);

/* 呼吸灯线程控制（0=停止，1=启动） */
int xg_gpio_breathing_light(int enable);
int xg_gpio_power_led_set(int status);

/* 直接控制 LED（用于手动测试，0=灭，1=亮） */
int xg_gpio_led_set(int led_id, int value);

/* 反初始化 GPIO */
void xg_gpio_deinit(void);

#endif /* __XG1X2_GPIO_H__ */
