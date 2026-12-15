#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

/*============================================================================
 * 独立按键模块（EXTI 中断版）—— 野火指南者 STM32F103
 * ---------------------------------------------------------------------------
 * 硬件连接（与工程原有 bsp_key.h 一致，不用改接线）：
 *   K1 -> PA0  ，外部下拉，按下 = 高电平 -> EXTI0
 *   K2 -> PC13 ，外部下拉，按下 = 高电平 -> EXTI13（与 EXTI10~15 共用入口）
 *
 * 设计要点：
 *   1. EXTI 中断函数只做「清标志 + 关本线 + 记时间戳 + 置 pending」，快进快出；
 *   2. 消抖挪到主循环 KEY_Process()，用 Delay_GetTick() 的 1ms 节拍做
 *      非阻塞确认，中断里绝不延时，按住也不会连跳；
 *   3. 中断映射、上升沿触发、NVIC 全部在本模块内完成，调用方只需 KEY_Init()
 *      + 循环 KEY_Process() + 取事件。
 *==========================================================================*/
#define KEY_PRESSED      1                 /* 按下 = 高电平 */

/* K1 : PA0 / EXTI0 */
#define KEY1_PORT        GPIOA
#define KEY1_PIN         GPIO_Pin_0
/* K2 : PC13 / EXTI13 */
#define KEY2_PORT        GPIOC
#define KEY2_PIN         GPIO_Pin_13

/* 消抖确认时间（ms）：用 1ms 节拍计时，可按手感调整 */
#define KEY_DEBOUNCE_MS  20u

void    KEY_Init(void);
/* 必须在 main 的 while(1) 里循环调用，完成非阻塞消抖 */
void    KEY_Process(void);
/* 取出并清除一次按下事件：1 = 本次确认到一次有效按下 */
uint8_t KEY1_GetPressEvent(void);
uint8_t KEY2_GetPressEvent(void);

#endif /* __KEY_H */
