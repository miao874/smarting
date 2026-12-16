#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/*============================================================================
 * FreeRTOSConfig.h —— 野火指南者 STM32F103ZE (Cortex-M3, 72MHz)
 * FreeRTOS Kernel V10.5.1 配置
 *
 * 关键点：
 *  - SysTick 由 FreeRTOS 接管（configTICK_RATE_HZ=1000，1ms 节拍）
 *  - 中断优先级分组用组4（全 4 位抢占优先级），vPortSVCHandler 等
 *    在 FreeRTOS.h 里通过 xPortSysTickHandler 映射，需配合 Delay.c 去掉
 *    它自己的 SysTick_Handler（本工程已用条件编译处理）
 *  - 堆用 heap_4.c，configTOTAL_HEAP_SIZE 按 F103ZE 的 64KB RAM 分配
 *==========================================================================*/

/* 让 FreeRTOS 头能拿到 SystemCoreClock */
extern uint32_t SystemCoreClock;

#define configUSE_PREEMPTION                    1
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configCPU_CLOCK_HZ                      ( SystemCoreClock )
#define configTICK_RATE_HZ                      ( ( TickType_t ) 1000 )
#define configMAX_PRIORITIES                    ( 5 )
#define configMINIMAL_STACK_SIZE                ( ( uint16_t ) 128 )
#define configTOTAL_HEAP_SIZE                   ( ( size_t ) ( 12 * 1024 ) )
#define configMAX_TASK_NAME_LEN                 ( 16 )
#define configUSE_TRACE_FACILITY                0
#define configUSE_16_BIT_TICKS                  0
#define configIDLE_SHOULD_YIELD                 1
#define configUSE_MUTEXES                       1
#define configQUEUE_REGISTRY_SIZE               8
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1
#define configUSE_QUEUE_SETS                    0
#define configUSE_TIME_SLICING                  1
#define configUSE_APPLICATION_TASK_TAG          0
#define configCHECK_FOR_STACK_OVERFLOW          0
#define configUSE_MALLOC_FAILED_HOOK            0
#define configUSE_TICKLESS_IDLE                 0
#define configSUPPORT_STATIC_ALLOCATION         0
#define configSUPPORT_DYNAMIC_ALLOCATION        1

/* 软件定时器（本工程未用，保留配置以便扩展） */
#define configUSE_TIMERS                        0
#define configTIMER_TASK_PRIORITY               ( configMAX_PRIORITIES - 1 )
#define configTIMER_QUEUE_LENGTH                5
#define configTIMER_TASK_STACK_DEPTH            ( configMINIMAL_STACK_SIZE * 2 )

/* Cortex-M3 中断优先级：STM32 用 4 位优先级（NVIC_PriorityGroup_4） */
#define configPRIO_BITS                         4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY         15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    5
#define configKERNEL_INTERRUPT_PRIORITY \
    ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )

/* 把 FreeRTOS 的中断处理函数映射到启动文件里的 CMSIS 函数名 */
#define vPortSVCHandler        SVC_Handler
#define xPortPendSVHandler     PendSV_Handler
#define xPortSysTickHandler    SysTick_Handler

/* 断言：出错时关中断并死循环，方便调试 */
#define configASSERT( x )   if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for( ;; ); }

/* 任务通知（queue.c/tasks.c 需要） */
#define configUSE_TASK_NOTIFICATIONS   1

/* 工程中用到的 API 必须显式包含，否则对应函数不会被编译进 tasks.c */
#define INCLUDE_vTaskDelay                  1
#define INCLUDE_vTaskDelayUntil             1
#define INCLUDE_vTaskDelete                 1
#define INCLUDE_vTaskSuspend                1
#define INCLUDE_vTaskPrioritySet            1
#define INCLUDE_uxTaskPriorityGet           1
#define INCLUDE_eTaskGetState               1
#define INCLUDE_xTaskGetCurrentTaskHandle   1
#define INCLUDE_xTaskGetSchedulerState      1
#define INCLUDE_xTaskGetIdleTaskHandle      1

#endif /* FREERTOS_CONFIG_H */
