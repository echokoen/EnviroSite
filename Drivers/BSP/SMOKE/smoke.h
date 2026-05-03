#ifndef __SMOKE_H
#define __SMOKE_H 

#include "sys.h"
#include <stdio.h>

#define SMOKE_BUF_LEN  32
#define SMOKE_THRESHOLD 2000	// ADC值阈值


extern uint16_t smoke_avg;
extern uint16_t smoke_buf[SMOKE_BUF_LEN];  // 保存采样结果

void smoke_adc_init(void);
uint16_t smoke_val(void);


#endif
