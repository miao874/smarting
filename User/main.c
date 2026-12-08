#include "stm32f10x.h"
#include "Delay.h"
#include "bsp_beep.h"
#include "beep_state.h"

int main(void)
{
    /* 1. 滴答定时器初始化（提供 Delay_a） */
    Delay_Init();

    /* 2. 蜂鸣器 GPIO 初始化（PA8） */
    BEEP_Init();

    /* 3. 状态机初始化 */
    BeepState_Init();

    /* 4. 主循环：不停跑状态机，蜂鸣器响 500ms / 停 500ms 交替 */
    while (1)
    {
        BeepState_Run();
    }
}
