#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f10x.h"

/*============================================================================
 * DHT11 温湿度传感器驱动（奥松 DHT11，单总线）
 * ---------------------------------------------------------------------------
 * 接线（根据接线照片判断，请核对！改这里一行即可换引脚）：
 *   DATA(橙) -> PC4   （JP4 右列 C4 针）
 *   GND (灰) -> GND
 *   VCC (红) -> 3V3   规范接法；若你现在接在 GPIO 上，建议改接 3V3
 *   注意：DATA 与 VCC 之间需焊一个 4.7kΩ 上拉电阻（模块板通常已自带）
 *
 * 若你的 DATA 实际接在别的脚，只改下面 DHT11_CLK / DHT11_PORT / DHT11_PIN 三行。
 *==========================================================================*/
#define DHT11_CLK        RCC_APB2Periph_GPIOC
#define DHT11_PORT       GPIOC
#define DHT11_PIN        GPIO_Pin_4          /* <-- DATA 引脚：PC4 */

/* DHT11 采集到的数据（整数部分即截图里显示的 Temp/Humi） */
typedef struct {
    uint8_t humi_int;     /* 湿度整数 %RH */
    uint8_t humi_dec;     /* 湿度小数（DHT11 一般为 0） */
    uint8_t temp_int;     /* 温度整数 ℃ */
    uint8_t temp_dec;     /* 温度小数 */
    uint8_t sign;         /* 0=正温度，1=负温度 */
} DHT11_Data_t;

/* 微秒延时初始化（用 Cortex-M3 DWT 循环计数器，精确），在 DHT11_Init 里自动调用 */
void    DHT11_Init(void);

/* 读取一次传感器：返回 0=成功，非 0=失败(1~5 为错误码) */
uint8_t DHT11_Read(DHT11_Data_t *data);

#endif /* __DHT11_H */
