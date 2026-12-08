#include "beep_state.h"
#include "bsp_beep.h"
#include "Delay.h"

/* 响 / 不响的时间，单位 ms —— 改这里就能自定义节奏 */
#define BEEP_ON_TIME    500      /* 响 500ms */
#define BEEP_OFF_TIME   500      /* 停 500ms */

static BeepState s_state = BEEP_STATE_OFF;

void BeepState_Init(void)
{
    s_state = BEEP_STATE_OFF;
    BEEP_OFF();
}

/* 状态机：响 -> 停 -> 响 -> 停 ... 循环 */
void BeepState_Run(void)
{
    switch (s_state)
    {
        case BEEP_STATE_OFF:
            BEEP_ON();                  /* 进入"响"状态 */
            Delay_a(BEEP_ON_TIME);      /* 保持 500ms */
            s_state = BEEP_STATE_ON;    /* 切换到"响" */
            break;

        case BEEP_STATE_ON:
            BEEP_OFF();                 /* 进入"不响"状态 */
            Delay_a(BEEP_OFF_TIME);     /* 保持 500ms */
            s_state = BEEP_STATE_OFF;   /* 切换到"不响" */
            break;

        default:
            s_state = BEEP_STATE_OFF;
            break;
    }
}
