/*============================================================================
 * main.c —— 七色流水灯 + K1/K2 外部中断 + USART1 串行回显（整合版）
 * 野火指南者 STM32F103VET6，标准外设库
 *
 * 硬件连接（保持与原来一致，不用改接线）：
 *   RGB LED（共阳，低电平点亮）: R=PB5, G=PB0, B=PB1
 *   蜂鸣器 BEEP : PA8，高电平响
 *   K1 : PA0，外部下拉，按下 = 高电平 -> EXTI0
 *   K2 : PC13，外部下拉，按下 = 高电平 -> EXTI13
 *   USART1 : PA9(TX) / PA10(RX)，115200-8-N-1，USB 转串口
 *
 * 模块化说明（回应老师"别把中断函数全塞进一个文件"的建议）：
 *   按键 EXTI 初始化 + 两个中断函数 + 非阻塞消抖 -> key.c / key.h
 *   USART 初始化 + 接收中断 + 回显             -> usart.c / usart.h
 *   1ms 时基                                    -> Delay.c
 *   main.c 只负责外设初始化和主循环的业务逻辑。
 *==========================================================================*/
#include "stm32f10x.h"
#include "Delay.h"
#include "bsp_rgb_led.h"
#include "bsp_beep.h"
#include "key.h"
#include "usart.h"

/* 每种颜色点亮时间，单位 ms */
#define RGB_LED_DELAY_MS   500u

/* 七色显示函数表：红绿蓝黄青品红白 */
typedef void (*ColorSetFunc)(void);

static const ColorSetFunc s_color_funcs[7] = {
    RGB_LED_RedOn,
    RGB_LED_GreenOn,
    RGB_LED_BlueOn,
    RGB_LED_YellowOn,
    RGB_LED_CyanOn,
    RGB_LED_MagentaOn,
    RGB_LED_WhiteOn
};

int main(void)
{
    uint8_t  color_index = 0;
    uint8_t  led_on  = 1;              /* 1=七色循环显示，0=熄灭（K1 翻转） */
    uint8_t  beep_on = 0;              /* 1=响，0=停（K2 翻转） */
    uint32_t color_tick;

    /* 中断优先级分组：2 位抢占 + 2 位子优先级（按键抢占 1，串口抢占 2） */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    /* 外设初始化 */
    Delay_Init();                      /* SysTick 1ms 时基，供消抖和换色计时 */
    RGB_LED_Init();
    BEEP_Init();
    KEY_Init();                        /* K1/K2 EXTI 中断（key.c） */
    USART_Init_Config();               /* USART1 115200 + RXNE 中断回显（usart.c） */

    /* 上电开场白，串口助手可直接看到 */
    USART_SendString("=== STM32F103 RGB + EXTI KEY + USART ECHO ===\r\n");
    USART_SendString("115200-8-N-1. Type a char, MCU echoes it back.\r\n");
    USART_SendString("K1 toggles LED, K2 toggles BEEP.\r\n");

    color_tick = Delay_GetTick();

    while (1)
    {
        /* 1. 按键消抖确认（key.c，非阻塞，内部只做电平检查） */
        KEY_Process();

        /* 2. K1：翻转 LED 总开关 */
        if (KEY1_GetPressEvent()) {
            led_on = !led_on;
            if (led_on) {
                color_tick = Delay_GetTick();
                s_color_funcs[color_index]();   /* 立刻亮当前色，不等 500ms */
            } else {
                RGB_LED_Off();
            }
        }

        /* 3. K2：翻转蜂鸣器 */
        if (KEY2_GetPressEvent()) {
            beep_on = !beep_on;
            if (beep_on) {
                BEEP_ON();
            } else {
                BEEP_OFF();
            }
        }

        /* 4. 非阻塞 500ms 换色：用 SysTick 的 1ms 节拍比较，不空转 */
        if (led_on && ((Delay_GetTick() - color_tick) >= RGB_LED_DELAY_MS)) {
            color_tick = Delay_GetTick();
            color_index++;
            if (color_index > 6) {
                color_index = 0;
            }
        }

        if (led_on) {
            s_color_funcs[color_index]();
        }

        /* 串行 echo 完全由 usart.c 的 USART1_IRQHandler 完成，主循环无需干预 */
    }
}
