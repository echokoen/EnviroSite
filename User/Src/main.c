// ---------------- system头文件 ----------------
#include "sys.h"
#include "usart.h"
#include "delay.h"

// ---------------- 应用层头文件 ----------------
#include "app_task.h"
#include "app_wifi.h"

// ---------------- 中间层头文件 ----------------
#include "./MALLOC/malloc.h"


// ---------------- 驱动层头文件 ----------------
#include "./BSP/BEEP/beep.h"
#include "./BSP/DHT11/dht11.h"
#include "./BSP/KEY/key.h"
#include "./BSP/LCD/lcd.h"
#include "./BSP/LED/led.h"
#include "./BSP/MPU6050/mpu6050.h"
#include "./BSP/PUMP/pump.h"
#include "./BSP/SMOKE/smoke.h"
#include "./BSP/WIFI/drv_wifi.h"
#include "./BSP/IWDG/iwdg.h"
#include "./BSP/SRAM/sram.h"

#include "mcu_config.h"

// ---------------- 标准库头文件 ----------------


// ---------------- 局部静态变量定义 ----------------


// ---------------- 全局变量定义 ----------------



static void system_init(void);
static void hardware_init(void);
static void lcd_show(void);


// ---------------- 函数实现 ----------------
int main(void)
{   
	system_init();       // 系统相关初始化
	hardware_init();	 // 硬件相关初始化
	
	lcd_show();
	
	app_task_init();

	
	vTaskStartScheduler();
	
	for(;;);
}


/**
 * @brief   系统初始化
 * @param   无
 * @retval  无
 * @note    HAL库、系统时钟、延时函数、调试串口初始化
 * @date    2024-07-10
 */
static void system_init(void)
{
	HAL_Init();                         	/* 初始化HAL库 */
	sys_stm32_clock_init(336, 8, 2, 7);		/* 设置时钟,168Mhz */
	delay_init(168);                        /* 延时初始化 */
	usart_debug_init(115200);               /* 调试串口初始化为115200 */
	usart3_init();
	
	
}

/**
 * @brief   硬件驱动相关初始化
 * @param   无
 * @retval  无
 * @note    
 * @date    2024-07-10
 */
static void hardware_init(void)
{
    led_init();                         /* LED初始化 */
    lcd_init();                         /* LCD初始化 */
    key_init();                         /* 按键初始化 */
    sram_init();                        /* SRAM初始化 */
	
	
	#ifdef ENABLE_SENSOR_TASK
	dht11_init();				        /* dht11初始化 */
	#endif
	
	
	smoke_adc_init();					/* mq2烟雾传感器初始化 */
	beep_init();						/* 蜂鸣器初始化 */
	
	#ifdef	ENABLE_WIFI_TASK
	DrvInitWifiModule();				/* WIFI初始化 */
	#endif
	
	iwdg_init(IWDG_PRESCALER_64, 2500);  /* 预分频数为64,重载值为2500,溢出时间约为5s */
}

/**
 * @brief   LCD初始显示界面
 * @param   无
 * @retval  无
 * @note    
 * @date    2024-07-10
 */
static void lcd_show()
{   
//	lcd_show_string(10, 10, 220, 32, 32, "STM32", RED);
//    lcd_show_string(10, 47, 220, 24, 24, "Task Create & Del", RED);
//    lcd_show_string(10, 76, 220, 16, 16, "ATOM@ALIENTEK", RED);
    
//    lcd_draw_rectangle(5, 110, 115, 314, BLACK);
//    lcd_draw_rectangle(125, 110, 234, 314, BLACK);
//    lcd_draw_line(5, 130, 115, 130, BLACK);
//    lcd_draw_line(125, 130, 234, 130, BLACK);
//    lcd_show_string(15, 111, 110, 16, 16, "Task1: 000", BLUE);
//    lcd_show_string(135, 111, 110, 16, 16, "Task2: 000", BLUE);
}

/**
 * @brief  FREERTOS低功耗钩子函数
 * @param   无
 * @retval  无
 * @note    
 * @date    2024-07-10
 */
void vPortSuppressTicksAndSleep(TickType_t xExpectedIdleTime)
{
    // 只打印关键日志，尽量少用printf避免阻塞
    static uint8_t print_flag = 0;
    if(print_flag == 0) {
        print_flag = 1;
        //printf("准备进入低功耗，空闲时间:%u ticks\r\n", (unsigned int)xExpectedIdleTime);
    }

    __disable_irq();
    if(eTaskConfirmSleepModeStatus() == eAbortSleep)
    {
        __enable_irq();
        print_flag = 0;  // 恢复打印
        return;
    }

    SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;
    __enable_irq();
    __WFI();  // MCU进入睡眠，等待中断唤醒

    print_flag = 0;  // 唤醒后恢复打印
}





