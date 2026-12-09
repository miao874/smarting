#include "rgb_led.h"

void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 打开 GPIOB 时钟 */
    RCC_APB2PeriphClockCmd(LED_CLK, ENABLE);

    /* PB5 / PB0 / PB1 推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = LED_R_PIN | LED_G_PIN | LED_B_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    /* 上电全灭 */
    LED_ALL_OFF();
}
