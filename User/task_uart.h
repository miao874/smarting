#ifndef __TASK_UART_H
#define __TASK_UART_H

#include "FreeRTOS.h"
#include "queue.h"

/* 串口接收队列：USART1_IRQHandler 写入，task_uart 读出回显（长度32，元素uint8_t） */
extern QueueHandle_t g_uart_rx_queue;

/* 创建接收队列，在 USART_Config 之前调用 */
void UART_QueueCreate(void);

/* 串口回显子任务 */
void vTaskUart(void *pvParameters);

#endif
