/*
 * GPIO Stub - 用于 x86 测试，不访问实际硬件
 * 所有函数返回成功/默认值
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* 忽略 GPIO 初始化（无硬件） */
int xg_gpio_init(void) {
    printf("[GPIO Stub] init (no hardware)\n");
    return 0;
}

/* LED 控制 - 静默忽略 */
int xg_gpio_set_led(int led_id, int state) {
    return 0;
}

/* 按钮状态 - 总是返回 0（未按下） */
int xg_gpio_get_button(int btn_id) {
    return 0;
}

/* 清理 - 静默 */
void xg_gpio_cleanup(void) {}
