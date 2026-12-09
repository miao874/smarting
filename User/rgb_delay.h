#ifndef __RGB_DELAY_H
#define __RGB_DELAY_H

#include "stm32f10x.h"

/* 滴答定时器初始化：1ms 中断一次 */
void Delay_Init(void);

/* 自定义毫秒延时：Delay_a(100) 表示延时 100ms */
void Delay_a(uint32_t ms);

#endif
