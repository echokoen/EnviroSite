#ifndef __DHT11_H
#define __DHT11_H 

#include "./SYSTEM/sys.h"

/******************************************************************************************/
/* DHT11 引脚 定义 */

#define DHT11_DQ_GPIO_PORT                  GPIOG
#define DHT11_DQ_GPIO_PIN                   GPIO_PIN_9
#define DHT11_DQ_GPIO_CLK_ENABLE()          do{ __HAL_RCC_GPIOG_CLK_ENABLE(); }while(0)     /* PG口时钟使能 */

/******************************************************************************************/

/* IO操作函数 */
#define DHT11_DQ_OUT(x)     do{ x ? \
                                HAL_GPIO_WritePin(DHT11_DQ_GPIO_PORT, DHT11_DQ_GPIO_PIN, GPIO_PIN_SET) : \
                                HAL_GPIO_WritePin(DHT11_DQ_GPIO_PORT, DHT11_DQ_GPIO_PIN, GPIO_PIN_RESET); \
                            }while(0)                                                       /* 数据端口输出 */
#define DHT11_DQ_IN         HAL_GPIO_ReadPin(DHT11_DQ_GPIO_PORT, DHT11_DQ_GPIO_PIN)         /* 数据端口输入 */

extern	uint8_t temperature;
extern  uint8_t humidity;

uint8_t dht11_init(void);   /* 初始化DHT11 */
uint8_t dht11_check(void);  /* 检测是否存在DHT11 */
uint8_t dht11_read_data(uint8_t *temp,uint8_t *humi);   /* 读取温湿度 */


#endif
							
//int main(void)
//{
//    uint8_t t = 0;
//    uint8_t temperature;
//    uint8_t humidity;
//    
//    HAL_Init();                         /* 初始化HAL库 */
//    sys_stm32_clock_init(336, 8, 2, 7); /* 设置时钟, 168Mhz */
//    delay_init(168);                    /* 延时初始化 */
//    usart_init(115200);                 /* 串口初始化为115200 */
//    led_init();                         /* 初始化LED */
//    lcd_init();                         /* 初始化LCD */
//    
//    lcd_show_string(30, 50, 200, 16, 16, "STM32", RED);
//    lcd_show_string(30, 70, 200, 16, 16, "DHT11 TEST", RED);
//    lcd_show_string(30, 90, 200, 16, 16, "ATOM@ALIENTEK", RED);

//    while (dht11_init())    /* DHT11初始化 */
//    {
//        lcd_show_string(30, 110, 200, 16, 16, "DHT11 Error", RED);
//        delay_ms(200);
//        lcd_fill(30, 110, 239, 130 + 16, WHITE);
//        delay_ms(200);
//    }

//    lcd_show_string(30, 110, 200, 16, 16, "DHT11 OK", RED);
//    lcd_show_string(30, 130, 200, 16, 16, "Temp:  C", BLUE);
//    lcd_show_string(30, 150, 200, 16, 16, "Humi:  %", BLUE);

//    while (1)
//    {
//        if (t % 10 == 0)    /* 每100ms读取一次 */
//        {
//            dht11_read_data(&temperature, &humidity);             /* 读取温湿度值 */
//            lcd_show_num(30 + 40, 130, temperature, 2, 16, BLUE); /* 显示温度 */
//            lcd_show_num(30 + 40, 150, humidity, 2, 16, BLUE);    /* 显示湿度 */
//        }

//        delay_ms(10);
//        t++;

//        if (t == 20)
//        {
//            t = 0;
//            LED0_TOGGLE();  /* LED0闪烁 */
//        }
//    }
//}


