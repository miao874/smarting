/*============================================================================
 * task_led.c —— LED 子任务
 * 七色灯循环：红->绿->蓝->黄->青->品红->白，每色 500ms。
 * 用 xTaskNotifyWait 等待超时来驱动换色（等价于周期延时），
 * 同时接收按键任务发来的通知：K1 -> 暂停/继续颜色流动。
 *==========================================================================*/
#include "FreeRTOS.h"
#include "task.h"
#include "bsp_rgb_led.h"
#include "task_led.h"
#include "task_key.h"

#define LED_COLOR_PERIOD_MS    500

TaskHandle_t g_led_task_handle = NULL;

/* 七种颜色的设置函数指针表 */
typedef void (*ColorSetFunc)(void);
static ColorSetFunc s_color_funcs[] = {
    RGB_LED_RedOn,
    RGB_LED_GreenOn,
    RGB_LED_BlueOn,
    RGB_LED_YellowOn,
    RGB_LED_CyanOn,
    RGB_LED_MagentaOn,
    RGB_LED_WhiteOn
};
#define LED_COLOR_COUNT   (sizeof(s_color_funcs) / sizeof(s_color_funcs[0]))

void vTaskLED(void *pvParameters)
{
    uint8_t idx = 0;
    uint8_t paused = 0;
    uint32_t notify_value = 0;
    BaseType_t got;

    (void)pvParameters;

    for (;;) {
        /* 等一个周期：期间若收到按键通知会立即返回 */
        got = xTaskNotifyWait(0, 0, &notify_value,
                              LED_COLOR_PERIOD_MS / portTICK_PERIOD_MS);
        if (got == pdTRUE) {
            if ((notify_value & KEY_NOTIFY_LED_TOGGLE) != 0) {
                paused = !paused;              /* K1：暂停/继续切换 */
            }
            continue;                          /* 收到通知不换色，重新计时 */
        }

        if (!paused) {
            s_color_funcs[idx]();
            idx++;
            if (idx >= LED_COLOR_COUNT) {
                idx = 0;
            }
        }
    }
}
