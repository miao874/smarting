#ifndef __BEEP_STATE_H
#define __BEEP_STATE_H

#include "stm32f10x.h"

/* SOS 状态机：S(短x3) -> O(长x3) -> S(短x3) -> 静默 -> 重来 */
typedef enum
{
    BEEP_STATE_S1 = 0,      /* 第1个字母 S：3个短音 */
    BEEP_STATE_O,           /* 第2个字母 O：3个长音 */
    BEEP_STATE_S2,          /* 第3个字母 S：3个短音 */
    BEEP_STATE_REST         /* 一轮结束，静默后再循环 */
} BeepState;

void BeepState_Init(void);
void BeepState_Run(void);

#endif
