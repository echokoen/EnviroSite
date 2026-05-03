#ifndef _DELAY_H_
#define _DELAY_H_

#include <stdint.h>
#include "sys.h"


void delay_init(uint16_t sysclk);           /* 初始化延迟函数 */
void delay_ms(uint16_t nms);                /* 延时nms */
void delay_us(uint32_t nus);                /* 延时nus */


//void delay_init(void);
//void delay_ms(uint32_t nMs);
//void delay_us(uint32_t nUs);

#endif
