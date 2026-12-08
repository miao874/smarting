#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

/* 滴答定时器：1ms 中断一次 */
void Delay_Init(void);

/* 自定义毫秒延时：Delay_a(100) 表示延时 100ms */
void Delay_a(uint32_t ms);

/* 返回上电以来的毫秒数（非阻塞状态机可用） */
uint32_t Delay_GetTick(void);

#endif
