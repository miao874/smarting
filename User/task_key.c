/*============================================================================
 * task_key.c —— 按键子任务
 * K1(PA0)/K2(PC13) 按下沿检测，用“周期扫描 + 连续两次确认”做非阻塞消抖，
 * 不占用 CPU 空转。K1 -> 通知 LED 任务暂停/继续；K2 -> 串口打印提示。
 *==========================================================================*/
#include "FreeRTOS.h"
#include "task.h"
#include "bsp_key.h"
#include "bsp_usart.h"
#include "task_key.h"
#include "task_led.h"

#define KEY_SCAN_PERIOD_MS    10u    /* 扫描周期 10ms */
#define KEY_CONFIRM_COUNT     2u     /* 连续 2 次检测到按下才算数(约20ms消抖) */

void vTaskKey(void *pvParameters)
{
    uint8_t k1_count = 0;
    uint8_t k2_count = 0;
    uint8_t k1_level;
    uint8_t k2_level;

    (void)pvParameters;

    for (;;) {
        vTaskDelay(KEY_SCAN_PERIOD_MS / portTICK_PERIOD_MS);

        k1_level = GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN);
        k2_level = GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN);

        /* K1：连续检测到按下累积计数，松开清零；达到阈值触发一次 */
        if (k1_level == KEY_PRESSED) {
            if (k1_count < KEY_CONFIRM_COUNT) {
                k1_count++;
            }
        } else {
            k1_count = 0;
        }
        if (k1_count == KEY_CONFIRM_COUNT) {
            k1_count = KEY_CONFIRM_COUNT + 1;     /* 防止持续触发 */
            if (g_led_task_handle != NULL) {
                xTaskNotify(g_led_task_handle, KEY_NOTIFY_LED_TOGGLE, eSetBits);
            }
            Usart_SendString(DEBUG_USARTx, "[KEY] K1 -> LED pause/resume\r\n");
        }

        /* K2：同样消抖，串口打印一行（蜂鸣器任务独立运行不受影响） */
        if (k2_level == KEY_PRESSED) {
            if (k2_count < KEY_CONFIRM_COUNT) {
                k2_count++;
            }
        } else {
            k2_count = 0;
        }
        if (k2_count == KEY_CONFIRM_COUNT) {
            k2_count = KEY_CONFIRM_COUNT + 1;
            Usart_SendString(DEBUG_USARTx, "[KEY] K2 pressed\r\n");
        }
    }
}
