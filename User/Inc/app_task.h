#ifndef __APP_TASK_H
#define __APP_TASK_H

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
// ---------------- 宏定义 ----------------



// ---------------- 数据类型定义 ----------------
/**
 * @brief  任务创建配置结构体
 */
typedef struct {
    TaskFunction_t     entry_func;     /* 任务入口函数 */
    const char        *task_name;      /* 任务名称字符串 */
    uint16_t           stack_depth;    /* 任务堆栈大小（单位：word） */
    void              *param;          /* 任务函数参数指针 */
    UBaseType_t        priority;       /* 任务优先级 */
    TaskHandle_t      *task_handle;    /* 任务句柄指针 */
	uint8_t 			enable;		   /*任务模块使能*/
} task_config_s;


/**
 * @brief  传感器数据结构
 */
typedef enum {
    SENSOR_TYPE_DHT11,     /**< DHT11 温湿度传感器 */
    SENSOR_TYPE_MQ2,       /**< MQ-2 烟雾传感器 */
    MONITOR_TYPE_STACK     /**< 系统任务栈监控信息 */
} SensorType_t;

typedef struct {
    SensorType_t type;   /**< 消息类型，标示 union 中有效的数据结构 */

    union {
        struct {
            uint8_t temperature;  /**< 温度值 (℃) */
            uint8_t humidity;     /**< 湿度值 (%) */
        } dht11;                 /**< DHT11 温湿度数据 */

        struct {
            uint16_t smoke_value; /**< MQ-2 烟雾浓度 ADC 值 */
        } mq2;                   /**< MQ-2 烟雾传感器数据 */

        struct {
            uint16_t task_stack;      /**< 任务栈监控值 */
        } monitor_stack;         /**< 系统任务栈监控数据 */

    } data;                      /**< 传输的数据载体 */
} SensorMessage_t;


/* ---------------- 外部变量声明 ---------------- */
extern QueueHandle_t xSensorDataQueue;
extern QueueHandle_t xSensorDataQueue_LCD;
extern QueueHandle_t xSensorDataQueue_Modbus;

extern task_config_s g_app_task_init_par;


// 函数声明

void app_task_init(void);
BaseType_t task_create(const task_config_s *config);

#endif
