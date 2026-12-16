/*============================================================================
 * task_beep.c —— 蜂鸣器子任务
 * 把原 beep_state.c 的 SOS 状态机改成任务里的顺序流程：
 *   原方案：BeepState_Run() 里 Delay_a() 阻塞空转
 *   现方案：vTaskDelay() 让出 CPU，蜂鸣器响/停期间别的任务照常运行
 *==========================================================================*/
#include "FreeRTOS.h"
#include "task.h"
#include "bsp_beep.h"
#include "task_beep.h"

#define DOT_MS         100u
#define DASH_MS        (3u * DOT_MS)
#define GAP_MS         DOT_MS
#define LETTER_GAP_MS  (3u * DOT_MS)
#define WORD_GAP_MS    (7u * DOT_MS)

/* 响一段时间，再用 FreeRTOS 延时停一段时间 */
static void Beep_Blip(uint32_t on_ms, uint32_t off_ms)
{
    BEEP_ON();
    vTaskDelay(on_ms / portTICK_PERIOD_MS);
    BEEP_OFF();
    vTaskDelay(off_ms / portTICK_PERIOD_MS);
}

void vTaskBeep(void *pvParameters)
{
    (void)pvParameters;

    BEEP_OFF();

    for (;;) {
        /* S：短 短 短 */
        Beep_Blip(DOT_MS, GAP_MS);
        Beep_Blip(DOT_MS, GAP_MS);
        Beep_Blip(DOT_MS, LETTER_GAP_MS);

        /* O：长 长 长 */
        Beep_Blip(DASH_MS, GAP_MS);
        Beep_Blip(DASH_MS, GAP_MS);
        Beep_Blip(DASH_MS, LETTER_GAP_MS);

        /* S：短 短 短 */
        Beep_Blip(DOT_MS, GAP_MS);
        Beep_Blip(DOT_MS, GAP_MS);
        Beep_Blip(DOT_MS, GAP_MS);

        /* 一轮结束，静默 */
        vTaskDelay(WORD_GAP_MS / portTICK_PERIOD_MS);
    }
}
