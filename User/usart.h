#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"
#include <stdio.h>

/*============================================================================
 * usart.c —— 独立串口模块（USART1 中断接收回显）
 * 野火指南者：USART1 = PA9(TX) / PA10(RX)，板载 USB 转串口接的就是这一路
 *
 * 老师点评中"串行 echo 完全没有踪迹"的补齐：
 *   USART 初始化 + 中断接收 + 原样回显，全部在本模块，主循环无需干预。
 *==========================================================================*/
#define USARTx                       USART1
#define USART_CLK                    RCC_APB2Periph_USART1
#define USART_BAUDRATE               115200

#define USART_GPIO_CLK               RCC_APB2Periph_GPIOA
#define USART_TX_GPIO_PORT           GPIOA
#define USART_TX_GPIO_PIN            GPIO_Pin_9     /* PA9  = TX */
#define USART_RX_GPIO_PORT           GPIOA
#define USART_RX_GPIO_PIN            GPIO_Pin_10    /* PA10 = RX */

#define USART_IRQn                   USART1_IRQn

void USART_Init_Config(void);
void USART_SendByte(uint8_t data);
void USART_SendString(char *str);

#endif /* __USART_H */
