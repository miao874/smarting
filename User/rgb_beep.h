#ifndef __RGB_BEEP_H
#define __RGB_BEEP_H

#include "stm32f10x.h"

/*
 * 野火指南者原理图：BEEP 网络接 PA8
 * PA8 经 1K 电阻驱动 S8050(NPN)，高电平响、低电平不响
 */
#define BEEP_PORT   GPIOA
#define BEEP_PIN    GPIO_Pin_8
#define BEEP_CLK    RCC_APB2Periph_GPIOA

#define BEEP_ON()   GPIO_SetBits(BEEP_PORT, BEEP_PIN)
#define BEEP_OFF()  GPIO_ResetBits(BEEP_PORT, BEEP_PIN)

void BEEP_Init(void);

/* 响一次：响 ms 毫秒后自动关闭 */
void BEEP_Once(uint16_t ms);

#endif
