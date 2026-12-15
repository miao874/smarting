/*============================================================================
 * key.c —— 独立按键模块（EXTI 中断版）
 * 野火指南者 STM32F103：K1=PA0/EXTI0，K2=PC13/EXTI13，外部下拉，按下为高
 *
 * 老师点评中指出的三处缺失，在本文件里一次补齐：
 *   1) EXTI0_IRQHandler / EXTI15_10_IRQHandler 的完整实现（见文件末尾）；
 *   2) EXTI 中断映射（GPIO_EXTILineConfig）与上升沿触发配置（EXTI_Init）；
 *   3) 中断函数从 main 里拆出来，独立成 key.c，便于模块化。
 *
 * 消抖方案：中断里只置标志 + 记录时间戳（快进快出，不延时）；
 *           主循环 KEY_Process() 用 Delay_GetTick() 的 1ms 节拍做非阻塞确认。
 *==========================================================================*/
#include "key.h"
#include "Delay.h"

/* 每个按键一个状态：pending=中断来过等待确认，time=中断时间戳，event=已确认事件 */
typedef struct {
    uint8_t  pending;
    uint32_t time;
    uint8_t  event;
} KeyCtx_t;

static KeyCtx_t s_key1;
static KeyCtx_t s_key2;

/*----------------------------------------------------------------------------
 * KEY_Init：GPIO + EXTI 映射 + 上升沿触发 + NVIC
 *---------------------------------------------------------------------------*/
void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 1. 开 GPIOA、GPIOC、AFIO 时钟（EXTI 映射必须开 AFIO） */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC
                           | RCC_APB2Periph_AFIO, ENABLE);

    /* 2. PA0 / PC13 浮空输入：外部下拉，松开=低、按下=高 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);

    /* 3. EXTI 中断映射：PA0 -> EXTI0，PC13 -> EXTI13（老师点名的缺失项） */
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource0);
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOC, GPIO_PinSource13);

    /* 4. 上升沿触发（按下瞬间）：中断模式，使能两条线（老师点名的缺失项） */
    EXTI_InitStructure.EXTI_Line    = EXTI_Line0 | EXTI_Line13;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    /* 5. NVIC：使能 EXTI0 与 EXTI15_10 两个通道（优先级分组由 main 统一设置） */
    NVIC_InitStructure.NVIC_IRQChannel                   = EXTI0_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;
    NVIC_Init(&NVIC_InitStructure);

    /* 6. 状态清零 */
    s_key1.pending = 0;
    s_key1.time = 0;
    s_key1.event = 0;
    s_key2.pending = 0;
    s_key2.time = 0;
    s_key2.event = 0;
}

/*----------------------------------------------------------------------------
 * KEY_Process：非阻塞消抖确认，必须在主循环里循环调用
 *---------------------------------------------------------------------------*/
static void Key_Confirm(KeyCtx_t *ctx, GPIO_TypeDef* port, uint16_t pin, uint32_t line)
{
    if (ctx->pending && ((Delay_GetTick() - ctx->time) >= KEY_DEBOUNCE_MS)) {
        /* 消抖窗口到：再读一次引脚，仍是按下才算有效事件 */
        if (GPIO_ReadInputDataBit(port, pin) == KEY_PRESSED) {
            ctx->event = 1;
        }
        ctx->pending = 0;
        EXTI->PR  = line;        /* 写 1 清掉消抖期间残留的边沿标志 */
        EXTI->IMR |= line;       /* 重新使能该线，等待下一次按下 */
    }
}

void KEY_Process(void)
{
    Key_Confirm(&s_key1, KEY1_PORT, KEY1_PIN, ((uint32_t)1 << 0));
    Key_Confirm(&s_key2, KEY2_PORT, KEY2_PIN, ((uint32_t)1 << 13));
}

uint8_t KEY1_GetPressEvent(void)
{
    uint8_t e = s_key1.event;
    s_key1.event = 0;
    return e;
}

uint8_t KEY2_GetPressEvent(void)
{
    uint8_t e = s_key2.event;
    s_key2.event = 0;
    return e;
}

/*============================================================================
 * 中断服务函数 —— 老师点评里"未完整展现"的核心，现完整实现并独立成文件
 * 快进快出：清标志 -> 关本线（防抖期间不重入）-> 记时间戳 -> 置 pending
 *==========================================================================*/
void EXTI0_IRQHandler(void)
{
    if (EXTI->PR & ((uint32_t)1 << 0)) {
        EXTI->PR  = ((uint32_t)1 << 0);        /* 清中断挂起位 */
        EXTI->IMR &= ~((uint32_t)1 << 0);      /* 暂时屏蔽，消抖后再开 */
        s_key1.time = Delay_GetTick();
        s_key1.pending = 1;
    }
}

void EXTI15_10_IRQHandler(void)
{
    if (EXTI->PR & ((uint32_t)1 << 13)) {
        EXTI->PR  = ((uint32_t)1 << 13);
        EXTI->IMR &= ~((uint32_t)1 << 13);
        s_key2.time = Delay_GetTick();
        s_key2.pending = 1;
    }
}
