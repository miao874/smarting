#include "rgb_delay.h"

/*
 * 注意：本文件定义了 SysTick_Handler。
 * 若工程 stm32f10x_it.c 里也有 SysTick_Handler，请把它注释掉，只留这一份。
 */

static volatile uint32_t s_tick = 0;   /* 每 1ms 加 1 */

void Delay_Init(void)
{
    /* SystemCoreClock = 72MHz，除以 1000 得到 1ms 中断 */
    SysTick_Config(SystemCoreClock / 1000);
}

void SysTick_Handler(void)
{
    s_tick++;
}

/* 毫秒延时：用减法比较，计数器回绕也正确 */
void Delay_a(uint32_t ms)
{
    uint32_t start = s_tick;
    while ((uint32_t)(s_tick - start) < ms);
}
