/*============================================================================
 * main.c —— DHT11 温湿度采集 + USART1 串口打印（对应截图效果）
 *
 * 功能：每 2 秒读取一次 DHT11，通过串口按如下格式输出（与截图一致）：
 *           Temp:29C Humi:16%
 *
 * 硬件连接：
 *   DHT11 DATA(橙) -> PC4（见 dht11.h 的宏，可改）
 *         GND (灰) -> GND
 *         VCC (红) -> 3V3（DATA 与 VCC 间需 4.7k 上拉，模块通常自带）
 *   串口 TX=PA9 / RX=PA10，115200-8-N-1
 *
 * 说明：DHT11 规格要求两次通信间隔 >= 2s，故打印周期为 2s。
 *       上一版七色灯+按键+echo 已备份为 main_rgb_key_echo_backup.c。
 *==========================================================================*/
#include "stm32f10x.h"
#include <stdio.h>
#include "Delay.h"
#include "usart.h"
#include "dht11.h"

#define DHT11_SAMPLE_MS   2000u      /* 采样周期：DHT11 要求至少 2s */

int main(void)
{
    DHT11_Data_t data;
    uint32_t sample_tick;
    uint8_t ret;
    char msg[64];
    int temp;

    /* 中断优先级分组（串口中断用） */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    Delay_Init();          /* SysTick 1ms 时基 */
    USART_Init_Config();   /* USART1 115200 + 接收中断回显 */
    DHT11_Init();          /* DHT11 数据线初始化 */

    USART_SendString("=== DHT11 Temp & Humi (2s interval) ===\r\n");

    /* 以首个 tick 为基准，先等 2s 让 DHT11 越过上电初始化稳定期 */
    sample_tick = Delay_GetTick();

    while (1)
    {
        if ((Delay_GetTick() - sample_tick) >= DHT11_SAMPLE_MS) {
            sample_tick = Delay_GetTick();

            ret = DHT11_Read(&data);
            if (ret == 0) {
                /* 温度符号：DHT11 温度低 8 位最高位为 1 表示负温度 */
                temp = data.sign ? -(int)data.temp_int : (int)data.temp_int;
                sprintf(msg, "Temp:%dC Humi:%d%%\r\n", temp, data.humi_int);
            } else {
                /* 读失败时给出提示，便于排查接线/上拉电阻 */
                sprintf(msg, "DHT11 read error:%d\r\n", ret);
            }
            USART_SendString(msg);
        }
    }
}
