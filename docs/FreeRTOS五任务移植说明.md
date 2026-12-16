# FreeRTOS 五任务移植说明

## 一、做了什么

在 Demo_Code 工程引入 **FreeRTOS Kernel V10.5.1**（Keil/ARMCC 用 RVDS/ARM_CM3 移植层 + heap_4 内存管理），把原来的 5 个功能模块各自封装成独立任务，由 FreeRTOS 统一创建和调度。

**`main.c` 里不再有任何 while(1) 轮询**——初始化完成后调用 `vTaskStartScheduler()`，之后 CPU 全部交给内核调度。

## 二、五个任务一览

| 任务函数 | 文件 | 功能 | 优先级 | 栈(words) |
|---|---|---|---|---|
| `vTaskLED` | task_led.c/.h | RGB 七色灯循环；K1 可暂停/继续 | 2 | 128 |
| `vTaskBeep` | task_beep.c/.h | 蜂鸣器 SOS 节奏（... --- ...） | 2 | 128 |
| `vTaskKey` | task_key.c/.h | K1/K2 按键扫描 + 非阻塞消抖 | 3 | 128 |
| `vTaskUart` | task_uart.c/.h | 串口 echo：ISR 收字符入队，任务出队回显 | 3 | 128 |
| `vTaskDHT11` | task_dht11.c/.h | 每 2s 读 DHT11 并串口打印 Temp/Humi | 2 | 256 |

任务间通信示例：**K1 按下 → 按键任务用任务通知（`xTaskNotify`）通知 LED 任务暂停/继续颜色流动**，这是 RTOS 里任务协作的典型做法。

## 三、与裸机版相比改动的关键点

1. **SysTick 冲突**
   FreeRTOS 用 SysTick 产生 1ms 节拍（port.c 里的 `xPortSysTickHandler` 映射到 `SysTick_Handler`）。原来 `Delay.c` 里也有一个 `SysTick_Handler`，会重复定义。处理办法：`Delay.c` 里用 `#if !defined(USE_FREERTOS)` 包住它，工程中定义了 `USE_FREERTOS` 宏后该函数不参与编译（老的非 RTOS 工程仍可用）。

2. **中断优先级分组**
   Cortex-M3 上 FreeRTOS 要求 **NVIC 优先级组 4**（全部 4 位用于抢占优先级）。`bsp_usart.c` 原来用组 2，已改为：定义了 `USE_FREERTOS` 时用组 4，且 USART1 中断优先级设为 5（≥ `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY=5`），才能在 ISR 里安全调用 `xQueueSendFromISR`。

3. **串口 echo 改为中断 + 任务协作**
   裸机时 ISR 里直接回显；RTOS 下 ISR 只把收到的字符 `xQueueSendFromISR` 送进队列 `g_uart_rx_queue`，`vTaskUart` 从队列取出后回显——中断只做数据搬运，处理放到任务里。

4. **阻塞延时改为 vTaskDelay**
   蜂鸣器原来 `BeepState_Run()` 里用 `Delay_a()` 空转等待；现在 `task_beep.c` 用 `vTaskDelay()`，等待期间让出 CPU 给其它任务。按键消抖也从空循环改成"周期扫描 + 连续两次确认"，不占用 CPU 空转。

5. **DHT11 时序保护**
   DHT11 是 us 级单总线，`task_dht11.c` 在读取期间用 `taskENTER_CRITICAL()` 关中断，避免 SysTick(1ms) 打断空循环延时造成时序错误。采样间隔 2s 来自 DHT11 说明书（两次通信最小间隔）。

## 四、FreeRTOS 源码结构

```
FreeRTOS/
├── include/                      内核头文件（FreeRTOS.h / task.h / queue.h ...）
├── src/                          tasks.c queue.c list.c croutine.c
│                                 event_groups.c stream_buffer.c timers.c
├── portable/RVDS/ARM_CM3/        port.c portmacro.h（Keil ARMCC 移植层）
└── portable/MemMang/heap_4.c     动态内存分配（支持碎片整理）
```

配置文件：`User/FreeRTOSConfig.h`。关键配置：
- `configTICK_RATE_HZ = 1000`（1ms 节拍）
- `configTOTAL_HEAP_SIZE = 12KB`（F103ZE 64KB RAM）
- `configMAX_PRIORITIES = 5`
- `INCLUDE_vTaskDelay` 等 API 宏显式置 1（V10.5.1 需要，否则链接报 undefined symbol）

## 五、硬件接线（沿用之前确认的定义）

- RGB LED：R=PB5 / G=PB0 / B=PB1，共阳低电平亮
- 蜂鸣器：PA8 高电平响
- 按键：K1=PA0 / K2=PC13，按下为高电平
- 串口：USART1 PA9(TX)/PA10(RX)，115200-8-N-1
- DHT11：DATA=PC4（照片判断，如有出入改 `dht11.h` 顶部宏），VCC 接 3V3、GND 接地，DATA-VCC 间 4.7kΩ 上拉

## 六、编译与验证

- 用 Keil UV4 命令行完整编译验证：**0 Error, 0 Warning**
  - Program Size: Code=10748, RO-data=336, RW-data=180, ZI-data=13516
- 烧录后预期现象：
  1. RGB 七色灯每 500ms 换一色
  2. 蜂鸣器按 SOS 节奏响
  3. 串口每 2s 打印一行 `Temp:29C Humi:16%`，发字符原样回显、回车给 `> ` 提示符
  4. 按 K1 → 串口打印提示、七色灯暂停/继续；按 K2 → 串口打印提示
  5. 各任务互不阻塞：蜂鸣器响的时候 LED 照常换色、串口照常回显（这正是 RTOS 调度的效果）

## 七、原有代码保留

- 原 `main.c` 备份为 `User/main_before_freertos.c.bak`
- `bsp_usart.c` 用条件编译同时保留裸机/FreeRTOS 两种模式，不定义 `USE_FREERTOS` 时回退到原来的 ISR 直接回显
- 所有原有驱动、库文件均未删除
