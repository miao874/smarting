/*============================================================================
 * USART1 RXNE 中断接收 + 回显
 * 野火指南者 STM32F103ZE，PA9(TX)/PA10(RX)，115200-8-N-1
 * 收到字符立刻原样发回；收到回车(0x0D)补一个换行和 "> " 提示符
 *==========================================================================*/
#include "bsp_usart_cmd.h"

/* 命令字符：中断里写入，主循环读取后清零（volatile 防止被优化） */
volatile uint8_t g_rx_cmd = 0;

static void NVIC_Configuration(void)
{
    NVIC_InitTypeDef NVIC_InitStructure;

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    NVIC_InitStructure.NVIC_IRQChannel                   = DEBUG_USART_IRQ;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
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

/* 接收中断：读走 DR 即清 RXNE 标志，然后原样回显；
   若收到 '1'~'5' 命令字符，存到 g_rx_cmd 交给主循环执行动作。
   中断里只做「回显 + 存命令」，不在这里操作 LED/蜂鸣器，快进快出。 */
void DEBUG_USART_IRQHandler(void)
{
    uint8_t ucTemp;

    if (USART_GetITStatus(DEBUG_USARTx, USART_IT_RXNE) != RESET) {
        ucTemp = USART_ReceiveData(DEBUG_USARTx);
        Usart_SendByte(DEBUG_USARTx, ucTemp);

        if (ucTemp >= '1' && ucTemp <= '5')
            g_rx_cmd = ucTemp;              /* 只记录命令，动作留给主循环 */

        if (ucTemp == '\r') {
            Usart_SendString(DEBUG_USARTx, "\n> ");
        }
    }
}

