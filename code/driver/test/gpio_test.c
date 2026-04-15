/**
 * @file gpio_test.c
 * @brief GPIO驱动测试程序
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "xg1x2_gpio.h"
#include "xg1x2_common.h"

int main(int argc, char *argv[])
{
    int ret;
    int port;
    
    printf("=== GPIO Driver Test ===\n");
    
    /* 初始化GPIO */
    ret = xg_gpio_init();
    if (ret != 0) {
        fprintf(stderr, "GPIO init failed: %d\n", ret);
        return 1;
    }
    printf("GPIO initialized OK\n\n");
    
    /* 测试1: 获取当前光路 */
    printf("[Test 1] Get current switch port\n");
    port = xg_gpio_switch_get();
    printf("Current port: %d\n\n", port);
    
    /* 测试2: 切换到光路1 */
    printf("[Test 2] Switch to port 1\n");
    ret = xg_gpio_switch_set(1);
    printf("Result: %d\n", ret);
    port = xg_gpio_switch_get();
    printf("Current port: %d\n\n", port);
    
    /* 测试3: 切换到光路2 */
    printf("[Test 3] Switch to port 2\n");
    ret = xg_gpio_switch_set(2);
    printf("Result: %d\n", ret);
    port = xg_gpio_switch_get();
    printf("Current port: %d\n\n", port);
    
    /* 测试4: LED控制 */
    printf("[Test 4] LED control\n");
    ret = xg_gpio_led_set(XG_LED_POWER, XG_LED_ON);
    printf("Power LED ON: %d\n", ret);
    ret = xg_gpio_led_set(XG_LED_POWER, XG_LED_OFF);
    printf("Power LED OFF: %d\n", ret);
    ret = xg_gpio_led_set(XG_LED_POWER, XG_LED_BREATHE);
    printf("Power LED BREATHE: %d\n\n", ret);
    
    /* 测试5: 呼吸灯模式 */
    printf("[Test 5] Breathing mode\n");
    ret = xg_gpio_led_breathing(1);
    printf("Breathing ON: %d\n", ret);
    sleep(3);
    ret = xg_gpio_led_breathing(0);
    printf("Breathing OFF: %d\n\n", ret);
    
    /* 测试6: 切换回光路1 */
    printf("[Test 6] Switch back to port 1\n");
    ret = xg_gpio_switch_set(1);
    printf("Result: %d\n", ret);
    port = xg_gpio_switch_get();
    printf("Current port: %d\n\n", port);
    
    /* 测试7: 读取光路状态 */
    printf("[Test 7] Get port status\n");
    int status1 = xg_gpio_status_get(1);
    int status2 = xg_gpio_status_get(2);
    printf("Port 1 status: %d\n", status1);
    printf("Port 2 status: %d\n", status2);
    
    /* 反初始化 */
    printf("\n=== Test Complete ===\n");
    xg_gpio_deinit();
    
    return 0;
}
