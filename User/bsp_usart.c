/*============================================================================
 * USART1 RXNE 中断接收 —— 兼容裸机 / FreeRTOS 两种模式
 * 野火指南者 STM32F103ZE，PA9(TX)/PA10(RX)，115200-8-N-1
 *
 * 裸机模式（未定义 USE_FREERTOS）：收到字符立刻原样回显（原有功能完整保留）
 * FreeRTOS 模式（定义 USE_FREERTOS）：ISR 只把收到的字符写入队列
 *   g_uart_rx_queue，回显由 task_uart 任务完成，
 *   体现「中断只搬运数据、任务做处理」的 RTOS 设计思想。
 *==========================================================================*/
#include "bsp_usart.h"

#if defined(USE_FREERTOS)
#include "FreeRTOS.h"
#include "queue.h"
#include "task_uart.h"       /* extern QueueHandle_t g_uart_rx_queue */
#endif

static void NVIC_Configuration(void)
{
    NVIC_InitTypeDef NVIC_InitStructure;

#if defined(USE_FREERTOS)
    /* FreeRTOS Cortex-M3 要求优先级分组 4（全部 4 位作抢占优先级）。
       外设中断优先级必须 >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY(5)
       才能在 ISR 里安全调用 FreeRTOS 的 ...FromISR API。 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
    NVIC_InitStructure.NVIC_IRQChannel                   = DEBUG_USART_IRQ;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 5;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
#else
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    NVIC_InitStructure.NVIC_IRQChannel                   = DEBUG_USART_IRQ;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
#endif
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

void USART_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;

    /* 1. 开时钟：GPIOA 在 APB2，USART1 也在 APB2 */
    DEBUG_USART_GPIO_APBxClkCmd(DEBUG_USART_GPIO_CLK, ENABLE);
    DEBUG_USART_APBxClkCmd(DEBUG_USART_CLK, ENABLE);

    /* 2. PA9 -> TX 推挽复用 */
    GPIO_InitStructure.GPIO_Pin   = DEBUG_USART_TX_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DEBUG_USART_TX_GPIO_PORT, &GPIO_InitStructure);

    /* 3. PA10 -> RX 浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = DEBUG_USART_RX_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(DEBUG_USART_RX_GPIO_PORT, &GPIO_InitStructure);

    /* 4. USART 参数：115200, 8 数据位, 1 停止位, 无校验, 无流控, 收发都开 */
    USART_InitStructure.USART_BaudRate            = DEBUG_USART_BAUDRATE;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(DEBUG_USARTx, &USART_InitStructure);

    /* 5. 开 RXNE 接收中断，最后使能串口 */
    NVIC_Configuration();
    USART_ITConfig(DEBUG_USARTx, USART_IT_RXNE, ENABLE);
    USART_Cmd(DEBUG_USARTx, ENABLE);
}

void Usart_SendByte(USART_TypeDef* pUSARTx, uint8_t data)
{
    USART_SendData(pUSARTx, data);
    while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TXE) == RESET);
}

void Usart_SendString(USART_TypeDef* pUSARTx, char *str)
{
    while (*str != '\0') {
        Usart_SendByte(pUSARTx, (uint8_t)*str);
        str++;
    }
    while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TC) == RESET);
}

/* 接收中断 */
void DEBUG_USART_IRQHandler(void)
{
#if defined(USE_FREERTOS)
    uint8_t ch;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (USART_GetITStatus(DEBUG_USARTx, USART_IT_RXNE) != RESET) {
        ch = (uint8_t)USART_ReceiveData(DEBUG_USARTx);   /* 读 DR 即清 RXNE */
        if (g_uart_rx_queue != NULL) {
            xQueueSendFromISR(g_uart_rx_queue, &ch, &xHigherPriorityTaskWoken);
        }
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
#else
    uint8_t ucTemp;
    if (USART_GetITStatus(DEBUG_USARTx, USART_IT_RXNE) != RESET) {
        ucTemp = USART_ReceiveData(DEBUG_USARTx);
        Usart_SendByte(DEBUG_USARTx, ucTemp);
        if (ucTemp == '\r') {
            Usart_SendString(DEBUG_USARTx, "\n> ");
        }
    }
#endif
}
