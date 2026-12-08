#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/* 野火指南者原理图：BEEP 网络接 PA8
   三极管驱动电路：PA8 输出高电平 -> 蜂鸣器响；低电平 -> 不响 */
#define BEEP_PORT       GPIOA
#define BEEP_PIN        GPIO_Pin_8
#define BEEP_PORT_CLK   RCC_APB2Periph_GPIOA

#define BEEP_ON()       GPIO_SetBits(BEEP_PORT, BEEP_PIN)
#define BEEP_OFF()      GPIO_ResetBits(BEEP_PORT, BEEP_PIN)

void BEEP_Init(void);

#endif
