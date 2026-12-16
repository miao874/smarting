/*============================================================================
 * main.c —— FreeRTOS 五任务整合版
 * 野火指南者 STM32F103ZE，FreeRTOS Kernel V10.5.1
 *
 * 5 个功能模块各自封装成独立任务，由 FreeRTOS 统一创建和调度：
 *   1. vTaskLED    —— RGB 七色灯循环（K1 可暂停/继续）
 *   2. vTaskBeep   —— 蜂鸣器 SOS 节奏
 *   3. vTaskKey    —— K1/K2 按键扫描 + 非阻塞消抖
 *   4. vTaskUart   —— 串口 echo（ISR 收字符入队，任务出队回显）
 *   5. vTaskDHT11  —— 每 2s 采集温湿度并串口打印
 *
 * main 里不再有任何 while(1) 轮询——初始化完成后启动调度器，
 * 之后 CPU 交给 FreeRTOS 调度。
 *==========================================================================*/
#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"

#include "bsp_rgb_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_usart.h"

#include "task_led.h"
#include "task_beep.h"
#include "task_key.h"
#include "task_uart.h"
#include "task_dht11.h"

/* 任务栈深度（单位：word，Cortex-M3 每 word 4 字节） */
#define STACK_LED       128
#define STACK_BEEP      128
#define STACK_KEY       128
#define STACK_UART      128
#define STACK_DHT11     256    /* sprintf 需要较大栈 */

/* 任务优先级：数值越大优先级越高 */
#define PRIO_LED        2
#define PRIO_BEEP       2
#define PRIO_KEY        3
#define PRIO_UART       3
#define PRIO_DHT11      2

int main(void)
{
    /* ---------- 1. 外设初始化 ---------- */
    RGB_LED_Init();
    BEEP_Init();
    KEY_Init();
    UART_QueueCreate();     /* 串口队列必须在开中断前建立 */
    USART_Config();         /* PA9/PA10, 115200, RXNE 中断 */

    Usart_SendString(DEBUG_USARTx,
                     "FreeRTOS 5 tasks: LED/BEEP/KEY/UART/DHT11\r\n");
    Usart_SendString(DEBUG_USARTx, "> ");

    /* ---------- 2. 统一创建 5 个子任务 ---------- */
    xTaskCreate(vTaskLED,   "LED",   STACK_LED,   NULL, PRIO_LED,   &g_led_task_handle);
    xTaskCreate(vTaskBeep,  "BEEP",  STACK_BEEP,  NULL, PRIO_BEEP,  NULL);
    xTaskCreate(vTaskKey,   "KEY",   STACK_KEY,   NULL, PRIO_KEY,   NULL);
    xTaskCreate(vTaskUart,  "UART",  STACK_UART,  NULL, PRIO_UART,  NULL);
    xTaskCreate(vTaskDHT11, "DHT11", STACK_DHT11, NULL, PRIO_DHT11, NULL);

    /* ---------- 3. 启动调度器：此后 main 不再写轮询 ---------- */
    vTaskStartScheduler();

    /* 正常不会执行到这里；只有堆内存不足导致调度器启动失败才会落入 */
    for (;;) {
    }
}
