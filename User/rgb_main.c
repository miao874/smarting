#include "stm32f10x.h"
#include "rgb_delay.h"
#include "rgb_led.h"
#include "rgb_beep.h"

/* ===== 时间参数（ms），想改快慢改这里 ===== */
#define LIGHT_MS    500      /* 每个颜色亮 500ms */
#define BEEP_MS      50      /* 亮灯时蜂鸣器响 50ms */
#define GAP_MS      200      /* 灭灯间隔 200ms */
#define WHITE_MS    800      /* 最后白色全亮 800ms */

/* ===== 状态机：红绿蓝红绿蓝白，共 7 次亮灯，然后重复 ===== */
typedef enum
{
    LED_ST_R1 = 0,      /* 第1次：红 */
    LED_ST_G1,          /* 第2次：绿 */
    LED_ST_B1,          /* 第3次：蓝 */
    LED_ST_R2,          /* 第4次：红 */
    LED_ST_G2,          /* 第5次：绿 */
    LED_ST_B2,          /* 第6次：蓝 */
    LED_ST_WHITE,       /* 第7次：红绿蓝全亮 = 白 */
    LED_ST_NUM
} LedState;

static LedState s_state = LED_ST_R1;

/* 点亮某个颜色，同时蜂鸣器响一次 */
static void Light(uint8_t color)
{
    LED_ALL_OFF();           /* 先全灭，保证一次只亮一种颜色 */

    switch (color)
    {
        case 0: LED_R_ON(); break;   /* 红 */
        case 1: LED_G_ON(); break;   /* 绿 */
        case 2: LED_B_ON(); break;   /* 蓝 */
        default: LED_ALL_ON(); break;/* 3：三色一起亮 = 白 */
    }

    BEEP_Once(BEEP_MS);      /* 亮灯的时候响一次 */
}

void LEDState_Run(void)
{
    uint8_t  color;
    uint16_t on_ms;

    /* 每个状态决定亮什么颜色、亮多久 */
    switch (s_state)
    {
        case LED_ST_R1:     color = 0; on_ms = LIGHT_MS; break;
        case LED_ST_G1:     color = 1; on_ms = LIGHT_MS; break;
        case LED_ST_B1:     color = 2; on_ms = LIGHT_MS; break;
        case LED_ST_R2:     color = 0; on_ms = LIGHT_MS; break;
        case LED_ST_G2:     color = 1; on_ms = LIGHT_MS; break;
        case LED_ST_B2:     color = 2; on_ms = LIGHT_MS; break;
        case LED_ST_WHITE:  color = 3; on_ms = WHITE_MS; break;
        default:            color = 0; on_ms = LIGHT_MS; break;
    }

    Light(color);            /* 亮灯 + 蜂鸣器响一次 */
    Delay_a(on_ms);
    LED_ALL_OFF();
    Delay_a(GAP_MS);

    /* 进入下一个状态，第 7 次之后回到第 1 次 */
    s_state = (LedState)((uint8_t)s_state + 1);
    if (s_state >= LED_ST_NUM) {
        s_state = LED_ST_R1;
    }
}

int main(void)
{
    Delay_Init();     /* 1. 滴答定时器，提供 Delay_a(ms) */
    LED_Init();       /* 2. RGB 灯 PB5/PB0/PB1 */
    BEEP_Init();      /* 3. 蜂鸣器 PA8 */

    while (1)
    {
        LEDState_Run();   /* 4. 状态机一直跑 */
    }
}
