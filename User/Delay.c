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
   ------------------------------------------------------------------
   引入 FreeRTOS 后，SysTick 由内核通过 xPortSysTickHandler 接管
   （FreeRTOSConfig.h 里映射到 SysTick_Handler）。为避免重复定义，
   当工程定义了 USE_FREERTOS 宏时，本函数不参与编译。
   老的非 RTOS 工程（未定义 USE_FREERTOS）仍使用本函数。 */
#if !defined(USE_FREERTOS)
void SysTick_Handler(void)
{
    s_tick++;
}
#endif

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
