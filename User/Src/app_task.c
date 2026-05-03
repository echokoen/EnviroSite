/* =========================== 头文件 =========================== */
// ---------------- 配置文件 ----------------
#include "mcu_config.h"

// ---------------- 应用层头文件 ----------------
#include "app_task.h"
#include "app_wifi.h"

// ---------------- 驱动层头文件 ----------------
#include "./BSP/LCD/lcd.h"
#include "./BSP/DHT11/dht11.h"
#include "./BSP/SMOKE/smoke.h"
#include "./BSP/IWDG/iwdg.h"
#include "./BSP/LED/led.h"
#include "./BSP/PUMP/pump.h"
#include "./BSP/KEY/key.h"
#include "./BSP/BEEP/beep.h"
#include "./BSP/MODBUS/modbus_master.h" 


// ---------------- 中间层头文件 ----------------

// ---------------- 标准库头文件 ----------------
#include <string.h>
#include <stdbool.h>
// ---------------- 局部静态变量定义 ----------------


// ---------------- 全局变量定义 ----------------
//警报状态
volatile bool g_alarm_active =false;

// ☆ LCD / Modbus 专用覆盖式队列（长度=1）
QueueHandle_t xSensorDataQueue_LCD    = NULL;
QueueHandle_t xSensorDataQueue_Modbus = NULL;


//互斥锁
SemaphoreHandle_t xLCDMutex = NULL;						//LCD互斥锁

//信号量
SemaphoreHandle_t xSmokeSemaphore = NULL;				//烟雾值二值信号量
SemaphoreHandle_t xAlarmCancelSemaphore  = NULL;  		//取消报警


/* =========================== 1 任务配置 =========================== */

// ---------------- sensor_task任务配置 ----------------
#define SENSOR_TASK_PRIO      2
#define SENSOR_TASK_STK_SIZE  128

#ifdef ENABLE_SENSOR_TASK


static TaskHandle_t g_sensor_task_handle = NULL;
void sensor_task(void *pvParameters);
task_config_s g_sensor_task_par = {
    .entry_func  = sensor_task,
    .task_name   = "sensor_task",
    .stack_depth = SENSOR_TASK_STK_SIZE,
    .param       = NULL,
    .priority    = SENSOR_TASK_PRIO,
    .task_handle = &g_sensor_task_handle,
    .enable      = 1,
};
#else
task_config_s g_sensor_task_par = {.enable = 0};
#endif


// ---------------- wifi_network_task任务配置 ----------------
#define WIFI_NETWORK_TASK_PRIO      4
#define WIFI_NETWORK_TASK_STK_SIZE  128

#ifdef ENABLE_WIFI_TASK
static TaskHandle_t g_wifi_network_task_handle = NULL;
void wifi_network_task(void *pvParameters);
task_config_s g_wifi_network_task_par = {
    .entry_func  = wifi_network_task,
    .task_name   = "wifi_network_task",
    .stack_depth = WIFI_NETWORK_TASK_STK_SIZE,
    .param       = NULL,
    .priority    = WIFI_NETWORK_TASK_PRIO,
    .task_handle = &g_wifi_network_task_handle,
    .enable      = 1,
};
#else
task_config_s g_wifi_network_task_par = {.enable = 0};
#endif

// ---------------- lcd_task任务配置 ----------------
#define LCD_TASK_PRIO      3
#define LCD_TASK_STK_SIZE  128

#ifdef ENABLE_LCD_TASK
static TaskHandle_t g_lcd_task_handle = NULL;
void lcd_task(void *pvParameters);
task_config_s g_lcd_task_par = {
    .entry_func  = lcd_task,
    .task_name   = "lcd_task",
    .stack_depth = LCD_TASK_STK_SIZE,
    .param       = NULL,
    .priority    = LCD_TASK_PRIO,
    .task_handle = &g_lcd_task_handle,
    .enable      = 1,
};
#else
task_config_s g_lcd_task_par = {.enable = 0};
#endif



// ---------------- alarm_task任务配置 ----------------
#define ALARM_TASK_PRIO       6
#define ALARM_TASK_STK_SIZE   1024

#ifdef ENABLE_ALARM_TASK
static TaskHandle_t g_alarm_task_handle = NULL;
void alarm_task(void *pvParameters);
task_config_s g_alarm_task_par = {
    .entry_func  = alarm_task,
    .task_name   = "alarm_task",
    .stack_depth = ALARM_TASK_STK_SIZE,
    .param       = NULL,
    .priority    = ALARM_TASK_PRIO,
    .task_handle = &g_alarm_task_handle,
    .enable      = 1,
};
#else
task_config_s g_alarm_task_par = {.enable = 0};
#endif

// ---------------- button_task任务配置 ----------------
#define BUTTON_TASK_PRIO      1
#define BUTTON_TASK_STK_SIZE  128

#ifdef ENABLE_BUTTON_TASK
static TaskHandle_t g_button_task_handle = NULL;
void button_task(void *pvParameters);
task_config_s g_button_task_par = {
    .entry_func  = button_task,
    .task_name   = "button_task",
    .stack_depth = BUTTON_TASK_STK_SIZE,
    .param       = NULL,
    .priority    = BUTTON_TASK_PRIO,
    .task_handle = &g_button_task_handle,
    .enable      = 1,
};
#else
task_config_s g_button_task_par = {.enable = 0};
#endif



#define MONITOR_TASK_PRIO       4
#define MONITOR_TASK_STK_SIZE   128

#ifdef ENABLE_MONITOR_TASK
static TaskHandle_t g_monitor_task_handle = NULL;
void monitor_task(void *pvParameters);
task_config_s g_monitor_task_par = {
    .entry_func  = monitor_task,
    .task_name   = "monitor_task",
    .stack_depth = MONITOR_TASK_STK_SIZE,
    .param       = NULL,
    .priority    = MONITOR_TASK_PRIO,
    .task_handle = &g_monitor_task_handle,
    .enable      = 1,
};
#else
task_config_s g_monitor_task_par = {.enable = 0};
#endif


// ----------------  Modbus_task任务配置 ----------------
#define MODBUS_TASK_PRIO      4
#define MODBUS_TASK_STK_SIZE  256

static TaskHandle_t g_modbus_task_handle = NULL;
void modbus_task(void *pvParameters);

task_config_s g_modbus_task_par = {
    .entry_func  = modbus_task,
    .task_name   = "modbus_task",
    .stack_depth = MODBUS_TASK_STK_SIZE,
    .param       = NULL,
    .priority    = MODBUS_TASK_PRIO,
    .task_handle = &g_modbus_task_handle,
    .enable      = 1,
};

/* =========================== 2 功能函数） =================== */

/**
 * @brief  创建任务（封装 xTaskCreate）
 * @param  config - 任务配置结构体指针
 * @retval pdPASS：创建成功；pdFAIL：参数非法或创建失败
 * @note   该函数的作用是检查参数，并简化xTaskCreate()需要输入大量结构体成员数据
 */
BaseType_t task_create(const task_config_s *config)
{
    BaseType_t result;

    if ((config == NULL) || (config->entry_func == NULL) || (config->task_name == NULL)) {
        return pdFAIL;
    }

    result = xTaskCreate(
                 config->entry_func,
                 config->task_name,
                 config->stack_depth,
                 config->param,
                 config->priority,
                 config->task_handle
             );
    return result;
}

/**
 * @brief       显示字符串
 * @param       x,y         : 起始坐标
 * @param       width,height: 区域大小
 * @param       size        : 选择字体 12/16/24/32
 * @param       p           : 字符串首地址
 * @param       color       : 字符串的颜色;
 * @retval      带锁 LCD 显示实现，给lcd_show_string()函数加互斥锁，调用更加安全
 */
static void lcd_safe_show_string(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                          uint8_t size, char *p, uint16_t color)
{
    if (xSemaphoreTake(xLCDMutex, pdMS_TO_TICKS(100)) == pdTRUE)
    {
        
        lcd_show_string(x, y, width, size, size, "                ", WHITE);

        lcd_show_string(x, y, width, size, size, p, color);

        xSemaphoreGive(xLCDMutex);
    }
}


/* ============================3 开始任务======================================== */
/**
 * @brief       start_task
 * @param       pvParameters : 传入参数(未用到)
 * @retval      无
 */
void app_task_init(void)
{

    //创建互斥锁
    xLCDMutex = xSemaphoreCreateMutex();

    //创建信号量
    xSmokeSemaphore = xSemaphoreCreateBinary();
    xAlarmCancelSemaphore = xSemaphoreCreateBinary();

    //创建消息队列（覆盖式）
#ifdef ENABLE_SENSOR_TASK
    xSensorDataQueue_LCD    = xQueueCreate(1, sizeof(SensorMessage_t));
    xSensorDataQueue_Modbus = xQueueCreate(1, sizeof(SensorMessage_t));
#endif

    /* ---- 创建任务 ---- */
    if (g_sensor_task_par.enable)
        task_create(&g_sensor_task_par);

    if (g_wifi_network_task_par.enable)
        task_create(&g_wifi_network_task_par);

    if (g_lcd_task_par.enable)
        task_create(&g_lcd_task_par);

    if (g_monitor_task_par.enable)
        task_create(&g_monitor_task_par);

    if (g_alarm_task_par.enable)
        task_create(&g_alarm_task_par);

    if (g_button_task_par.enable)
        task_create(&g_button_task_par);
	
	if (g_modbus_task_par.enable)
        task_create(&g_modbus_task_par);
	
}


/* ============================4 任务函数======================================== */
/**
 * @brief  传感器采集任务
 * @param  
 * @retval 
 * @note   
 */
static void sensor_task(void *pvParameters)
{
    SensorMessage_t msg;
    uint8_t temp = 0, humi = 0;
    TickType_t next = xTaskGetTickCount();

    while (1)
    {
        /* -------------------- MQ-2 采集（先） -------------------- */
        msg.type = SENSOR_TYPE_MQ2;
        msg.data.mq2.smoke_value = smoke_val();

        xQueueOverwrite(xSensorDataQueue_LCD,    &msg);
        xQueueOverwrite(xSensorDataQueue_Modbus, &msg);

        /* 给 LCD 稍微一点处理时间（可留可不留）*/
        vTaskDelay(pdMS_TO_TICKS(20));

        /* -------------------- DHT11 采集（后） -------------------- */
        if (dht11_read_data(&temp, &humi) == 0)
        {
            msg.type = SENSOR_TYPE_DHT11;
            msg.data.dht11.temperature = temp;
            msg.data.dht11.humidity    = humi;

            /* DHT11 最后写入 → 覆盖队列 → Modbus 必拿到 DHT11 最新值！ */
            xQueueOverwrite(xSensorDataQueue_LCD,    &msg);
            xQueueOverwrite(xSensorDataQueue_Modbus, &msg);
        }

        /* -------------------- 5 秒周期采样 -------------------- */
        vTaskDelayUntil(&next, pdMS_TO_TICKS(5000));
    }
}



/**
 * @brief  WIFI通信任务
 * @param  
 * @retval 
 * @note   
 */
static void wifi_network_task(void *pvParameters)
{

    while (1)
    {
		WifiNetworkTask();
		vTaskDelay(1000);
    }
}

/**
 * @brief lcd屏幕显示任务
 * @param  
 * @retval 
 * @note   
 */
static void lcd_task(void *pvParameters)
{
    SensorMessage_t msg;
    char linebuf[32];

    lcd_clear(WHITE);

    /* 标题显示 */
    char *title = "Environment Monitor";
    uint16_t title_x = (240 - strlen(title) * 8) / 2;
    lcd_show_string(title_x, 5, 240, 30, 16, title, RED);

    while (1)
    {
        /* 阻塞等待新消息 */
        if (xQueueReceive(xSensorDataQueue_LCD, &msg, portMAX_DELAY) == pdTRUE)
        {
            switch (msg.type)
            {
                case SENSOR_TYPE_DHT11:
                    sprintf(linebuf, "Temp:%dC Hum:%d%%",
                            msg.data.dht11.temperature,
                            msg.data.dht11.humidity);

                    lcd_safe_show_string(10, 30, 240, 20, 16, linebuf, RED);
                    break;

                case SENSOR_TYPE_MQ2:
                    sprintf(linebuf, "Smoke: %d",
                            msg.data.mq2.smoke_value);

                    lcd_safe_show_string(10, 60, 240, 20, 16, linebuf, RED);
                    break;

                default: break;
            }
        }
    }
}


/**
 * @brief 报警任务
 * @details 响应烟雾信号量；控制水泵与报警逻辑。
 */
static void alarm_task(void *pvParameters)
{
	
	while(1)
	{
		 // 等待烟雾触发
		if (xSemaphoreTake(xSmokeSemaphore, portMAX_DELAY) == pdTRUE)
        {
            g_alarm_active = true;
            printf(">>> 报警开始 <<<\r\n");

            // 启动警报
            //alarm_on();
            pump_on();

            while (g_alarm_active)
            {
                LED0(0);
                if (xSemaphoreTake(xAlarmCancelSemaphore, pdMS_TO_TICKS(300)) == pdTRUE)
                {
                    break;
                }
                LED0(1);
                if (xSemaphoreTake(xAlarmCancelSemaphore, pdMS_TO_TICKS(300)) == pdTRUE)
                {
                    break;
                }
                printf("报警中...\r\n");
            }

            // 取消警报
            alarm_off();
            pump_off();
            LED0(1);
            g_alarm_active = false;
            printf("<<< 报警取消 >>>\r\n");
        }
	}
}

/**
 * @brief 按键检测任务
 * @param  
 * @retval 
 * @note   
 */
static void button_task(void *pvParameters)
{
	TickType_t next = xTaskGetTickCount();
	
    while (1)
    {
        switch (key_scan(1))
        {
            case KEY0_PRES: // 取消警报
                xSemaphoreGive(xAlarmCancelSemaphore);
                printf("用户取消报警\r\n");
                break;

            case KEY1_PRES:
                // 其他功能
                break;

            case WKUP_PRES:
                // 其他功能
                break;
        }

         vTaskDelayUntil(&next, pdMS_TO_TICKS(100));
    }
}

/**
 * @brief 系统监测任务
 * @param  
 * @retval 
 * @note   监测各任务栈空间剩余值、堆空间使用状态、独立看门狗喂狗
 */
static void monitor_task(void *pvParameters)
{
    TickType_t next = xTaskGetTickCount();

    for (;;)
    {
        iwdg_feed();

#ifdef ENABLE_SENSOR_TASK
        UBaseType_t sensor_stack = uxTaskGetStackHighWaterMark(g_sensor_task_handle);
#else
        UBaseType_t sensor_stack = 0;
#endif
		
#ifdef ENABLE_LCD_TASK
        UBaseType_t lcd_stack    = uxTaskGetStackHighWaterMark(g_lcd_task_handle);
#else
        UBaseType_t lcd_stack    = 0;
#endif
		
#ifdef ENABLE_ALARM_TASK
        UBaseType_t alarm_stack  = uxTaskGetStackHighWaterMark(g_alarm_task_handle);
#else
        UBaseType_t alarm_stack  = 0;
#endif

//        printf("sensor:%lu, lcd:%lu, alarm:%lu\r\n",
//               (unsigned long)sensor_stack,
//               (unsigned long)lcd_stack,
//               (unsigned long)alarm_stack);

        if (sensor_stack < 50 || lcd_stack < 50) {
            printf("Warning: Stack low! sensor:%lu, lcd:%lu\r\n",
                   (unsigned long)sensor_stack,
                   (unsigned long)lcd_stack);
        }

//        printf("Heap Free: %zu, MinEver: %zu\r\n",
//               xPortGetFreeHeapSize(),
//               xPortGetMinimumEverFreeHeapSize());

        vTaskDelayUntil(&next, pdMS_TO_TICKS(4000));
    }
}



/* 任务：Modbus 主机发送传感器数据 */
static void modbus_task(void *pvParameters)
{
    mb_env_data_t env = {0};
    SensorMessage_t msg;

    Modbus_Master_Init();

    const TickType_t period = pdMS_TO_TICKS(1000);
    TickType_t next = xTaskGetTickCount();

    while(1)
    {
        /* 尝试一次性取完队列里的“最新一批”数据 */
        for (int i = 0; i < 5; i++)
        {
            if (xQueueReceive(xSensorDataQueue_Modbus, &msg, 0) == pdTRUE)
            {
                if (msg.type == SENSOR_TYPE_DHT11) {
                    env.temperature = (float)msg.data.dht11.temperature;
                    env.humidity    = (float)msg.data.dht11.humidity;
                } else if (msg.type == SENSOR_TYPE_MQ2) {
                    env.smoke       = msg.data.mq2.smoke_value;
                }
				printf("[MODBUS] T=%.1f H=%.1f S=%u\r\n",env.temperature, env.humidity, env.smoke);
            } else {
                break;
            }
        }

        /* 地址 = 1 */
        Modbus_Master_WriteEnvData(1, &env);

        vTaskDelayUntil(&next, period);
    }
}
