/*============================================================================
 * task_dht11.c —— 温湿度子任务
 * 每 2s 读一次 DHT11，通过 USART1 打印 "Temp:29C Humi:16%"。
 * DHT11 是 us 级单总线时序，读取过程用临界区关中断保护，
 * 避免 SysTick(1ms) 打断空循环延时造成时序错误。
 * 2s 间隔来自 DHT11 说明书：两次通信最小间隔 2s。
 *==========================================================================*/
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include "dht11.h"
#include "bsp_usart.h"
#include "task_dht11.h"

#define DHT11_SAMPLE_PERIOD_MS   2000u

void vTaskDHT11(void *pvParameters)
{
    DHT11_Data_t data;
    uint8_t ret;
    char buf[48];

    (void)pvParameters;

    DHT11_Init();
    vTaskDelay(1000 / portTICK_PERIOD_MS);   /* 上电后延时 1s 让传感器稳定 */

    for (;;) {
        /* 关中断保护单总线时序（读取约几 ms，tick 短暂停顿可接受） */
        taskENTER_CRITICAL();
        ret = DHT11_Read(&data);
        taskEXIT_CRITICAL();

        if (ret == 0) {
            sprintf(buf, "Temp:%dC Humi:%d%%\r\n",
                    (int)data.temp_int, (int)data.humi_int);
        } else {
            sprintf(buf, "DHT11 read error:%d\r\n", (int)ret);
        }
        Usart_SendString(DEBUG_USARTx, buf);

        vTaskDelay(DHT11_SAMPLE_PERIOD_MS / portTICK_PERIOD_MS);
    }
}
