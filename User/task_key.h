#ifndef __TASK_KEY_H
#define __TASK_KEY_H

/* 按键子任务：K1/K2 按下沿检测 + 非阻塞消抖，用任务通知控制 LED 任务 */
void vTaskKey(void *pvParameters);

/* LED 任务使用的通知值：1=切换颜色暂停/继续 */
#define KEY_NOTIFY_LED_TOGGLE   1u

#endif
