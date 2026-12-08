#include "Delay.h"

/* 毫秒计数器，每 1ms 中断加 1 */
static volatile uint32_t s_tick = 0;

void Delay_Init(void)
{
    /* SystemCoreClock 在 system_stm32f10x.c 中设为 72MHz
       72000000 / 1000 = 72000，即 1ms 中断一次 */
    SysTick_Config(SystemCoreClock / 1000);
}

/* SysTick 中断服务函数
   注意：若工程 stm32f10x_it.c 里已有空的 SysTick_Handler，请删掉那个，
   否则会与本函数重名冲突 */
void SysTick_Handler(void)
{
    s_tick++;
}

uint32_t Delay_GetTick(void)
{
    return s_tick;
}

/* 毫秒延时：记录起始 tick，等到差值达到 ms 为止。
   用减法比较，计数器溢出（回绕）时依然正确 */
void Delay_a(uint32_t ms)
{
    uint32_t start = s_tick;
    while ((s_tick - start) < ms);
}
