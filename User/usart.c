/*============================================================================
 * usart.c —— 独立串口模块（USART1 RXNE 中断接收 + 回显）
 * 野火指南者 STM32F103：PA9(TX)/PA10(RX)，115200-8-N-1
 *
 * 老师点评中"串行 echo 完全没有踪迹"的三处缺失在此补齐：
 *   1) USART 初始化（时钟 / GPIO / 波特率 / 收发使能）；
 *   2) 中断接收：使能 RXNE 中断 + NVIC 配置；
 *   3) 回显逻辑：中断里读到一个字节就原样写回（跑通 echo 的最简方式），
 *      收到回车额外补一个换行和 "> " 提示符，方便串口助手观察。
 *
 * 注意：本工程的 stm32f10x_it.c 里没有 USART1_IRQHandler，
 *       中断函数放在本文件（与 key.c 的中断函数归档方式一致）。
 *==========================================================================*/
#include "usart.h"

/* NVIC：USART1 中断，优先级低于按键（按键抢占 1，串口抢占 2） */
static void USART_NVIC_Config(void)
{
    NVIC_InitTypeDef NVIC_InitStructure;

    NVIC_InitStructure.NVIC_IRQChannel                   = USART_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 2;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/* USART 初始化：补上老师指出的缺失 */
void USART_Init_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;

    /* 1. 开时钟：GPIOA 与 USART1 都在 APB2 */
    RCC_APB2PeriphClockCmd(USART_GPIO_CLK | USART_CLK, ENABLE);

    /* 2. PA9 -> TX 复用推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = USART_TX_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(USART_TX_GPIO_PORT, &GPIO_InitStructure);

    /* 3. PA10 -> RX 浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = USART_RX_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(USART_RX_GPIO_PORT, &GPIO_InitStructure);

    /* 4. USART 参数：115200 / 8 数据位 / 1 停止位 / 无校验 / 无流控 / 收发都开 */
    USART_InitStructure.USART_BaudRate            = USART_BAUDRATE;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USARTx, &USART_InitStructure);

    /* 5. 开 RXNE 接收中断，最后使能串口 */
    USART_NVIC_Config();
    USART_ITConfig(USARTx, USART_IT_RXNE, ENABLE);
    USART_Cmd(USARTx, ENABLE);
}

void USART_SendByte(uint8_t data)
{
    USART_SendData(USARTx, data);
    while (USART_GetFlagStatus(USARTx, USART_FLAG_TXE) == RESET) {
        /* 等待发送完成 */
    }
}

void USART_SendString(char *str)
{
    while (*str != '\0') {
        USART_SendByte((uint8_t)*str);
        str++;
    }
    while (USART_GetFlagStatus(USARTx, USART_FLAG_TC) == RESET) {
        /* 等待最后一字节发送完成 */
    }
}

/*============================================================================
 * USART1 中断服务函数 —— 收到一个字节就往 DR(TXDR) 写回，跑通 echo
 *==========================================================================*/
void USART1_IRQHandler(void)
{
    uint8_t ch;

    if (USART_GetITStatus(USARTx, USART_IT_RXNE) != RESET) {
        ch = (uint8_t)USART_ReceiveData(USARTx); /* 读 DR 自动清 RXNE */
        USART_SendByte(ch);                      /* 原样回显 */
        if (ch == '\r') {
            USART_SendString("\n> ");
        }
    }
}
