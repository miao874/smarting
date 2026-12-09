#include "beep_state.h"
#include "bsp_beep.h"
#include "Delay.h"

/* SOS 节奏参数，单位 ms —— 改这里就能调快慢 */
#define DOT_MS         100u              /* 短音 . */
#define DASH_MS        (3u * DOT_MS)     /* 长音 - */
#define GAP_MS         DOT_MS            /* 同一字母内间隔：1个点 */
#define LETTER_GAP_MS  (3u * DOT_MS)     /* 字母之间间隔：3个点 */
#define WORD_GAP_MS    (7u * DOT_MS)     /* 一轮结束间隔：7个点 */

static BeepState s_state = BEEP_STATE_S1;
static uint8_t   s_count = 0;            /* 当前字母已响几次 */

void BeepState_Init(void)
{
    s_state = BEEP_STATE_S1;
    s_count = 0;
    BEEP_OFF();
}

/* 状态机：... --- ... 循环，SOS 求救信号 */
void BeepState_Run(void)
{
    switch (s_state)
    {
        case BEEP_STATE_S1:             /* S：短 短 短 */
            BEEP_ON();
            Delay_a(DOT_MS);
            BEEP_OFF();
            if (++s_count >= 3) {
                s_count = 0;
                Delay_a(LETTER_GAP_MS); /* S 和 O 之间停 3 个点 */
                s_state = BEEP_STATE_O;
            } else {
                Delay_a(GAP_MS);        /* 同一个字母内停 1 个点 */
            }
            break;

        case BEEP_STATE_O:              /* O：长 长 长 */
            BEEP_ON();
            Delay_a(DASH_MS);
            BEEP_OFF();
            if (++s_count >= 3) {
                s_count = 0;
                Delay_a(LETTER_GAP_MS); /* O 和 S 之间停 3 个点 */
                s_state = BEEP_STATE_S2;
            } else {
                Delay_a(GAP_MS);
            }
            break;

        case BEEP_STATE_S2:             /* S：短 短 短 */
            BEEP_ON();
            Delay_a(DOT_MS);
            BEEP_OFF();
            if (++s_count >= 3) {
                s_count = 0;
                s_state = BEEP_STATE_REST;
            } else {
                Delay_a(GAP_MS);
            }
            break;

        case BEEP_STATE_REST:           /* 静默 7 个点后重来 */
        default:
            BEEP_OFF();
            Delay_a(WORD_GAP_MS);
            s_state = BEEP_STATE_S1;
            break;
    }
}
