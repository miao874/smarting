/*============================================================================
 * 七色灯 + K1/K2 + 串口命令控制 —— SysTick 定时版（野火指南者 STM32F103）
 *
 * 硬件连接（与原来一致，不用改接线）：
 *   RGB LED（共阳）: PB0=绿 G, PB1=蓝 B, PB5=红 R —— 低电平点亮
 *   K1 : PA0，按下=高电平（EXTI0）      K2 : PC13，按下=高电平（EXTI13）
 *   蜂鸣器: PA8，高电平响
 *   串口1: PA9(TX)/PA10(RX)，115200-8-N-1
 *
 * 本版特点：所有定时全部用 SysTick 的 1ms 时基（Delay.c 的 Delay_GetTick），
 *   主循环没有任何 delay 空转；中断服务函数只置标志/存命令，动作在主循环做。
 *
 * 串口命令（在调试助手下方输入，点「手动发送」，会先原样回显到上方）：
 *   1 -> 红灯亮，500ms 后自动灭（SysTick 定时）；再恢复七色循环
 *   2 -> 红灯立即灭（保持熄灭，按 K1 或再输 1 恢复七色）
 *   3 -> 蜂鸣器响
 *   4 -> 蜂鸣器不响
 *   5 -> 所有东西都停（七色灯灭 + 蜂鸣器关）；再输一次 5 恢复运行
 *
 * 保留功能：K1 翻转七色灯开关；K2 翻转蜂鸣器；上电七色 500ms 循环。
 *==========================================================================*/

#include "stm32f10x.h"
#include "Delay.h"
#include "bsp_rgb_led.h"
#include "bsp_beep.h"
#include "bsp_usart_cmd.h"

/* ---------- 按键引脚（与原 bsp_key.h 一致） ---------- */
#define KEY1_PORT       GPIOA
#define KEY1_PIN        GPIO_Pin_0
#define KEY2_PORT       GPIOC
#define KEY2_PIN        GPIO_Pin_13
#define KEY_PRESSED     1                 /* 按下 = 高电平 */

/* ---------- 参数 ---------- */
#define RGB_LED_DELAY_MS   500u            /* 七色换色周期 500ms */
#define KEY_DEBOUNCE_MS    10u             /* 按键消抖 10ms */
#define RED_ON_MS          500u            /* 命令1：红灯点亮 500ms */

/*============================================================================
 * 全局标志：中断里置位，主循环里消费（volatile 防止编译器优化掉）
 *==========================================================================*/
static volatile uint8_t  s_key1_pending = 0;
static volatile uint32_t s_key1_time    = 0;
static volatile uint8_t  s_key2_pending = 0;
static volatile uint32_t s_key2_time    = 0;
static volatile uint8_t  s_key1_event   = 0;
static volatile uint8_t  s_key2_event   = 0;

/*============================================================================
 * 按键 GPIO + EXTI + NVIC 初始化
 *==========================================================================*/
static void KEY_EXTI_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC
                         | RCC_APB2Periph_AFIO, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = KEY1_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin  = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);

    AFIO->EXTICR[0] &= ~((uint32_t)0xF << 0);
    AFIO->EXTICR[0] |=  ((uint32_t)0x0 << 0);
    AFIO->EXTICR[3] &= ~((uint32_t)0xF << 4);
    AFIO->EXTICR[3] |=  ((uint32_t)0x2 << 4);

    EXTI->RTSR |=  ((uint32_t)1 << 0) | ((uint32_t)1 << 13);
    EXTI->FTSR &= ~(((uint32_t)1 << 0) | ((uint32_t)1 << 13));
    EXTI->PR   =  ((uint32_t)1 << 0) | ((uint32_t)1 << 13);
    EXTI->IMR  |=  ((uint32_t)1 << 0) | ((uint32_t)1 << 13);

    NVIC_InitStructure.NVIC_IRQChannel                   = EXTI0_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;
    NVIC_Init(&NVIC_InitStructure);
}

/* 外部中断 0：K1 */
void EXTI0_IRQHandler(void)
{
    if (EXTI->PR & ((uint32_t)1 << 0)) {
        EXTI->PR  = ((uint32_t)1 << 0);
        EXTI->IMR &= ~((uint32_t)1 << 0);
        s_key1_time    = Delay_GetTick();
        s_key1_pending = 1;
    }
}

/* 外部中断 1：K2（EXTI10~15 共用入口） */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI->PR & ((uint32_t)1 << 13)) {
        EXTI->PR  = ((uint32_t)1 << 13);
        EXTI->IMR &= ~((uint32_t)1 << 13);
        s_key2_time    = Delay_GetTick();
        s_key2_pending = 1;
    }
}

/* 非阻塞消抖：SysTick 计时满 10ms 再读引脚确认 */
static void KEY_Process(void)
{
    uint32_t now = Delay_GetTick();

    if (s_key1_pending && (now - s_key1_time >= KEY_DEBOUNCE_MS)) {
        if (GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == KEY_PRESSED)
            s_key1_event = 1;
        s_key1_pending = 0;
        EXTI->PR  = ((uint32_t)1 << 0);
        EXTI->IMR |= ((uint32_t)1 << 0);
    }

    if (s_key2_pending && (now - s_key2_time >= KEY_DEBOUNCE_MS)) {
        if (GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN) == KEY_PRESSED)
            s_key2_event = 1;
        s_key2_pending = 0;
        EXTI->PR  = ((uint32_t)1 << 13);
        EXTI->IMR |= ((uint32_t)1 << 13);
    }
}

/* 七色显示：红绿蓝黄青品红白 */
static void LED_ShowColor(uint8_t idx)
{
    switch (idx) {
        case 0: RGB_LED_RedOn();     break;   /* 红 */
        case 1: RGB_LED_GreenOn();   break;   /* 绿 */
        case 2: RGB_LED_BlueOn();    break;   /* 蓝 */
        case 3: RGB_LED_YellowOn();  break;   /* 黄 */
        case 4: RGB_LED_CyanOn();    break;   /* 青 */
        case 5: RGB_LED_MagentaOn(); break;   /* 品红 */
        case 6: RGB_LED_WhiteOn();   break;   /* 白 */
        default: break;
    }
}

/*============================================================================
 * 主程序
 *==========================================================================*/
int main(void)
{
    uint8_t  color_index = 0;
    uint8_t  led_on  = 1;                    /* 七色灯总开关：1=循环 0=熄灭 */
    uint8_t  beep_on = 0;                    /* 蜂鸣器状态 */
    uint8_t  all_stop = 0;                   /* 命令5：全部停止标志 */
    uint8_t  red_timer_active = 0;           /* 命令1：红灯500ms计时中 */
    uint32_t color_tick = 0;                 /* 七色换色节拍 */
    uint32_t red_tick   = 0;                 /* 红灯计时起点 */
    uint8_t  cmd;

    RGB_LED_Init();
    BEEP_Init();
    Delay_Init();                            /* 启动 SysTick 1ms 时基 */
    KEY_EXTI_Init();                         /* K1/K2 外部中断 */
    USART_Config();                          /* 串口1 115200 + RXNE 接收中断 */

    /* 上电开场白 */
    Usart_SendString(DEBUG_USARTx, "=== Task06 USART1 RXNE interrupt echo ===\r\n");
    Usart_SendString(DEBUG_USARTx, "Baud 115200 8-N-1. Type a char, MCU echoes it back.\r\n");
    Usart_SendString(DEBUG_USARTx, "KEY1 toggles LED, KEY2 toggles BEEP (task5 kept).\r\n");
    Usart_SendString(DEBUG_USARTx, "CMD: 1=RED 500ms  2=RED OFF  3=BEEP ON  4=BEEP OFF  5=ALL STOP\r\n");

    LED_ShowColor(color_index);

    while (1)
    {
        uint32_t now = Delay_GetTick();

        /* ---- 1. 按键事件 ---- */
        KEY_Process();

        if (s_key1_event) {
            s_key1_event = 0;
            led_on = !led_on;
            if (led_on) {
                all_stop = 0;
                red_timer_active = 0;
                color_tick = now;
                LED_ShowColor(color_index);
            } else {
                RGB_LED_Off();
            }
        }

        if (s_key2_event) {
            s_key2_event = 0;
            beep_on = !beep_on;
            if (beep_on) BEEP_ON();
            else         BEEP_OFF();
        }

        /* ---- 2. 串口命令（中断里只存字符，这里执行动作） ---- */
        cmd = g_rx_cmd;
        if (cmd) {
            g_rx_cmd = 0;                    /* 取走命令 */
            switch (cmd) {
                case '1':                    /* 红灯亮 500ms 后自动灭 */
                    all_stop = 0;
                    led_on = 0;              /* 暂停七色循环，避免覆盖红灯 */
                    red_timer_active = 1;
                    red_tick = now;
                    RGB_LED_RedOn();
                    Usart_SendString(DEBUG_USARTx, "RED ON 500ms\r\n");
                    break;

                case '2':                    /* 红灯立即灭 */
                    red_timer_active = 0;
                    led_on = 0;
                    RGB_LED_Off();
                    Usart_SendString(DEBUG_USARTx, "RED OFF\r\n");
                    break;

                case '3':                    /* 蜂鸣器响 */
                    beep_on = 1;
                    BEEP_ON();
                    Usart_SendString(DEBUG_USARTx, "BEEP ON\r\n");
                    break;

                case '4':                    /* 蜂鸣器停 */
                    beep_on = 0;
                    BEEP_OFF();
                    Usart_SendString(DEBUG_USARTx, "BEEP OFF\r\n");
                    break;

                case '5':                    /* 全部停止 / 再输一次恢复 */
                    all_stop = !all_stop;
                    if (all_stop) {
                        led_on = 0;
                        red_timer_active = 0;
                        beep_on = 0;
                        RGB_LED_Off();
                        BEEP_OFF();
                        Usart_SendString(DEBUG_USARTx, "ALL STOPPED\r\n");
                    } else {
                        led_on = 1;
                        color_tick = now;
                        LED_ShowColor(color_index);
                        Usart_SendString(DEBUG_USARTx, "RESUMED\r\n");
                    }
                    break;

                default:
                    break;
            }
        }

        /* ---- 3. 红灯 500ms 定时（SysTick）——到时自动灭并恢复七色 ---- */
        if (red_timer_active && (now - red_tick >= RED_ON_MS)) {
            red_timer_active = 0;
            led_on = 1;
            color_tick = now;
            LED_ShowColor(color_index);      /* 红灯灭，无缝接回当前七色 */
        }

        /* ---- 4. 七色循环：SysTick 满 500ms 换一色 ---- */
        if (!all_stop && !red_timer_active && led_on &&
            (now - color_tick >= RGB_LED_DELAY_MS)) {
            color_tick = now;
            color_index = (color_index + 1) % 7;
            LED_ShowColor(color_index);
        }
    }
}
