/*============================================================================
 * task_uart.c —— 串口回显子任务
 * ISR（bsp_usart.c）收到字符后写入队列，本任务从队列取出并原样回显，
 * 收到回车补 "\n> " 提示符。中断只做数据搬运，处理逻辑在任务里完成。
 *==========================================================================*/
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "bsp_usart.h"
#include "task_uart.h"

QueueHandle_t g_uart_rx_queue = NULL;

void vTaskUart(void *pvParameters)
{
    uint8_t ch;

    (void)pvParameters;

    /* 队列在创建任务前由 main 调用 UART_QueueCreate 建立 */
    for (;;) {
        if (xQueueReceive(g_uart_rx_queue, &ch, portMAX_DELAY) == pdTRUE) {
            Usart_SendByte(DEBUG_USARTx, ch);          /* 原样回显 */
            if (ch == '\r') {
                Usart_SendString(DEBUG_USARTx, "\n> ");
            }
        }
    }
}

/* 队列创建函数，在 main 中于 USART_Config 之前调用 */
void UART_QueueCreate(void)
{
    g_uart_rx_queue = xQueueCreate(32, sizeof(uint8_t));
}
