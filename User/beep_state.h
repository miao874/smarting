#ifndef __BEEP_STATE_H
#define __BEEP_STATE_H

#include "stm32f10x.h"

/* 蜂鸣器只有两个状态：不响、响 */
typedef enum
{
    BEEP_STATE_OFF = 0,
    BEEP_STATE_ON
} BeepState;

void BeepState_Init(void);
void BeepState_Run(void);

#endif
