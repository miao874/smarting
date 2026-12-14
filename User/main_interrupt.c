#include "stm32f10x.h"
#include "Delay.h"
#include "bsp_rgb_led.h"
#include "bsp_beep.h"

/* ---------- 按键引脚（与原 bsp_key.h 一致） ---------- */
#define KEY1_PORT       GPIOA
#define KEY1_PIN        GPIO_Pin_0
#define KEY2_PORT       GPIOC
#define KEY2_PIN        GPIO_Pin_13
#define KEY_PRESSED     1                 /* 按下 = 高电平 */

/* ---------- 参数 ---------- */
#define RGB_LED_DELAY_MS   500u            /* 每种颜色亮 500ms */
#define KEY_DEBOUNCE_MS    20u             /* 按键消抖时间 */

/*============================================================================
 * 全局标志：中断里置位，主循环里消费（volatile 防止编译器优化掉）
 *==========================================================================*/
static volatile uint8_t  s_key1_pending = 0;   /* K1 已触发，等待消抖确认 */
static volatile uint32_t s_key1_time    = 0;
static volatile uint8_t  s_key2_pending = 0;   /* K2 已触发，等待消抖确认 */
static volatile uint32_t s_key2_time    = 0;
static volatile uint8_t  s_key1_event   = 0;   /* K1 有效按键事件 */
static volatile uint8_t  s_key2_event   = 0;   /* K2 有效按键事件 */

/*============================================================================
 * 按键 GPIO + EXTI + NVIC 初始化
 *==========================================================================*/
static void KEY_EXTI_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 1. 开 GPIOA、GPIOC、AFIO 时钟（EXTI 映射必须开 AFIO） */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC
                         | RCC_APB2Periph_AFIO, ENABLE);

    /* 2. PA0 / PC13 浮空输入（外部已有下拉电阻，按下为高） */
    GPIO_InitStructure.GPIO_Pin   = KEY1_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin  = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);

    /* 3. EXTI 线映射：PA0 -> EXTI0；PC13 -> EXTI13
          EXTICR1[3:0] 管 EXTI0（端口码 PA=0）
          EXTICR4[7:4] 管 EXTI13（端口码 PC=2） */
    AFIO->EXTICR[0] &= ~((uint32_t)0xF << 0);
    AFIO->EXTICR[0] |=  ((uint32_t)0x0 << 0);
    AFIO->EXTICR[3] &= ~((uint32_t)0xF << 4);
    AFIO->EXTICR[3] |=  ((uint32_t)0x2 << 4);

    /* 4. 上升沿触发（按下瞬间），先清标志再使能中断 */
    EXTI->RTSR |=  ((uint32_t)1 << 0) | ((uint32_t)1 << 13);
    EXTI->FTSR &= ~(((uint32_t)1 << 0) | ((uint32_t)1 << 13));
    EXTI->PR   =  ((uint32_t)1 << 0) | ((uint32_t)1 << 13);   /* 写1清零 */
    EXTI->IMR  |=  ((uint32_t)1 << 0) | ((uint32_t)1 << 13);

    /* 5. NVIC：使能 EXTI0_IRQn 和 EXTI15_10_IRQn */
    NVIC_InitStructure.NVIC_IRQChannel                   = EXTI0_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;
    NVIC_Init(&NVIC_InitStructure);
}

/*============================================================================
 * 中断服务函数 1：K1 = PA0 = EXTI0
 * 只做三件事：清标志、暂时屏蔽本线、记录时间戳 —— 快进快出
 *==========================================================================*/
void EXTI0_IRQHandler(void)
{
    if (EXTI->PR & ((uint32_t)1 << 0)) {
        EXTI->PR  = ((uint32_t)1 << 0);        /* 清中断标志 */
        EXTI->IMR &= ~((uint32_t)1 << 0);      /* 屏蔽，消抖完成后再开 */
        s_key1_time    = Delay_GetTick();
        s_key1_pending = 1;
    }
}

/*============================================================================
 * 中断服务函数 2：K2 = PC13 = EXTI13（与 EXTI10~15 共用入口）
 *==========================================================================*/
void EXTI15_10_IRQHandler(void)
{
    if (EXTI->PR & ((uint32_t)1 << 13)) {
        EXTI->PR  = ((uint32_t)1 << 13);
        EXTI->IMR &= ~((uint32_t)1 << 13);
        s_key2_time    = Delay_GetTick();
        s_key2_pending = 1;
    }
}

/*============================================================================
 * 非阻塞消抖：中断里只记时间，主循环里满 20ms 再读引脚确认
 *==========================================================================*/
static void KEY_Process(void)
{
    uint32_t now = Delay_GetTick();

    if (s_key1_pending && (now - s_key1_time >= KEY_DEBOUNCE_MS)) {
        if (GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == KEY_PRESSED)
            s_key1_event = 1;                 /* 确认是一次有效按下 */
        s_key1_pending = 0;
        EXTI->PR  = ((uint32_t)1 << 0);       /* 清掉消抖期间残留的边沿 */
        EXTI->IMR |= ((uint32_t)1 << 0);      /* 重新允许 EXTI0 中断 */
    }

    if (s_key2_pending && (now - s_key2_time >= KEY_DEBOUNCE_MS)) {
        if (GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN) == KEY_PRESSED)
            s_key2_event = 1;
        s_key2_pending = 0;
        EXTI->PR  = ((uint32_t)1 << 13);
        EXTI->IMR |= ((uint32_t)1 << 13);
    }
}

/*============================================================================
 * 主程序
 *==========================================================================*/
int main(void)
{
    uint8_t  color_index = 0;
    uint8_t  led_on  = 1;                    /* 1=七色循环显示，0=熄灭 */
    uint8_t  beep_on = 0;                    /* 1=响，0=停 */
    uint32_t color_tick = 0;

    RGB_LED_Init();
    BEEP_Init();
    Delay_Init();                            /* 启动 SysTick 1ms 中断 */
    KEY_EXTI_Init();                         /* 配置 K1/K2 外部中断 */

    while (1)
    {
        /* 1. 处理按键事件（中断置位 -> 这里执行动作） */
        KEY_Process();

        if (s_key1_event) {
            s_key1_event = 0;
            led_on = !led_on;                /* K1：LED 亮/灭翻转 */
            if (!led_on) RGB_LED_Off();
        }

        if (s_key2_event) {
            s_key2_event = 0;
            beep_on = !beep_on;              /* K2：蜂鸣器响/停翻转 */
            if (beep_on) BEEP_ON();
            else         BEEP_OFF();
        }

        /* 2. 七色灯：由 SysTick 的 1ms 节拍计时，满 500ms 换一色 */
        if (led_on && (Delay_GetTick() - color_tick >= RGB_LED_DELAY_MS)) {
            color_tick = Delay_GetTick();
            color_index = (color_index + 1) % 7;
        }

        if (led_on) {
            switch (color_index) {
                case 0: RGB_LED_RedOn();     break;   /* 红 */
                case 1: RGB_LED_GreenOn();   break;   /* 绿 */
                case 2: RGB_LED_BlueOn();    break;   /* 蓝 */
                case 3: RGB_LED_YellowOn();  break;   /* 黄 = 红+绿 */
                case 4: RGB_LED_CyanOn();    break;   /* 青 = 绿+蓝 */
                case 5: RGB_LED_MagentaOn(); break;   /* 品红 = 红+蓝 */
                case 6: RGB_LED_WhiteOn();   break;   /* 白 = 红+绿+蓝 */
                default: break;
            }
        }
    }
}
