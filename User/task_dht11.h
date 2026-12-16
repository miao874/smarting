#ifndef __TASK_DHT11_H
#define __TASK_DHT11_H

/* 温湿度子任务：每 2s 读一次 DHT11 并通过串口打印 Temp/Humi */
void vTaskDHT11(void *pvParameters);

#endif
