#ifndef __TASK_LED_H
#define __TASK_LED_H

#include "FreeRTOS.h"
#include "task.h"

/* LED 子任务：RGB 七色灯循环，周期由 FreeRTOS 通知/延时驱动 */
void vTaskLED(void *pvParameters);

/* LED 任务句柄：main 创建时保存，按键任务用它发通知（K1 暂停/继续） */
extern TaskHandle_t g_led_task_handle;

#endif
