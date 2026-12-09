#ifndef __RGB_LED_H
#define __RGB_LED_H

#include "stm32f10x.h"

/*
 * 野火指南者原理图：三色灯共阳极接 3V3
 * LED_R -> PB5    LED_G -> PB0    LED_B -> PB1
 * 低电平点亮，高电平熄灭
 */
#define LED_R_PORT   GPIOB
#define LED_R_PIN    GPIO_Pin_5
#define LED_G_PORT   GPIOB
#define LED_G_PIN    GPIO_Pin_0
#define LED_B_PORT   GPIOB
#define LED_B_PIN    GPIO_Pin_1
#define LED_CLK      RCC_APB2Periph_GPIOB

#define LED_R_ON()   GPIO_ResetBits(LED_R_PORT, LED_R_PIN)
#define LED_R_OFF()  GPIO_SetBits(LED_R_PORT, LED_R_PIN)
#define LED_G_ON()   GPIO_ResetBits(LED_G_PORT, LED_G_PIN)
#define LED_G_OFF()  GPIO_SetBits(LED_G_PORT, LED_G_PIN)
#define LED_B_ON()   GPIO_ResetBits(LED_B_PORT, LED_B_PIN)
#define LED_B_OFF()  GPIO_SetBits(LED_B_PORT, LED_B_PIN)

#define LED_ALL_OFF()  do { LED_R_OFF(); LED_G_OFF(); LED_B_OFF(); } while (0)
#define LED_ALL_ON()   do { LED_R_ON();  LED_G_ON();  LED_B_ON();  } while (0)

void LED_Init(void);

#endif
