#include "stm32f10x.h"
#include "Delay.h"
#include "bsp_rgb_led.h"

/* 当前工程用 Delay.h / Delay_a() 提供毫秒延时；
   若换成 bsp_systick.h + Delay_ms()，把 include 改成 bsp_systick.h 并删掉下面这行即可 */
#define Delay_ms(ms)    Delay_a(ms)

/* 每种颜色点亮时间，单位 ms */
#define RGB_LED_DELAY_MS   500u

int main(void)
{
    /* 1. 滴答定时器初始化（提供 Delay_a） */
    Delay_Init();

    /* 2. RGB LED GPIO 初始化（PB0/PB1/PB5，共阳低电平点亮） */
    RGB_LED_Init();

    /* 3. 主循环：红 -> 绿 -> 蓝 -> 黄 -> 青 -> 品红 -> 白 七色循环，每色亮 500ms */
    while (1)
    {
        RGB_LED_RedOn();
        Delay_ms(RGB_LED_DELAY_MS);

        RGB_LED_GreenOn();
        Delay_ms(RGB_LED_DELAY_MS);

        RGB_LED_BlueOn();
        Delay_ms(RGB_LED_DELAY_MS);

        RGB_LED_YellowOn();     /* 红 + 绿 */
        Delay_ms(RGB_LED_DELAY_MS);

        RGB_LED_CyanOn();       /* 绿 + 蓝 */
        Delay_ms(RGB_LED_DELAY_MS);

        RGB_LED_MagentaOn();    /* 红 + 蓝 */
        Delay_ms(RGB_LED_DELAY_MS);

        RGB_LED_WhiteOn();      /* 红 + 绿 + 蓝 */
        Delay_ms(RGB_LED_DELAY_MS);
    }
}
