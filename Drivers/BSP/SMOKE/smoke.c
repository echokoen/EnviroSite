#include "smoke.h"

ADC_HandleTypeDef hadc2;
DMA_HandleTypeDef hdma_adc2;

uint16_t smoke_avg;
uint16_t smoke_buf[SMOKE_BUF_LEN];  // 保存采样结果


void smoke_adc_init()
{
	ADC_ChannelConfTypeDef sConfig = {0};
	
	hadc2.Instance = ADC2;
	hadc2.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
	hadc2.Init.Resolution = ADC_RESOLUTION_12B;
	hadc2.Init.ScanConvMode = DISABLE;
	hadc2.Init.ContinuousConvMode = ENABLE;			//连续转换模式
	hadc2.Init.DiscontinuousConvMode = DISABLE;
	hadc2.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
	hadc2.Init.ExternalTrigConv = ADC_SOFTWARE_START;
	hadc2.Init.DataAlign = ADC_DATAALIGN_RIGHT;
	hadc2.Init.NbrOfConversion = 1;
	hadc2.Init.DMAContinuousRequests = ENABLE;		//DMA持续请求数据流
	hadc2.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
	
	HAL_ADC_Init(&hadc2);
	
	sConfig.Channel = ADC_CHANNEL_0;
	sConfig.Rank = 1;
	sConfig.SamplingTime = ADC_SAMPLETIME_15CYCLES;
	
	HAL_ADC_ConfigChannel(&hadc2, &sConfig);
	
	HAL_ADC_Start_DMA(&hadc2, (uint32_t*)smoke_buf, SMOKE_BUF_LEN);

}


void HAL_ADC_MspInit(ADC_HandleTypeDef* adcHandle)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	if(adcHandle->Instance==ADC2)
	{
	__HAL_RCC_DMA2_CLK_ENABLE();
    __HAL_RCC_ADC2_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
	
	GPIO_InitStruct.Pin = GPIO_PIN_0;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
	
	hdma_adc2.Instance = DMA2_Stream2;
    hdma_adc2.Init.Channel = DMA_CHANNEL_1;
    hdma_adc2.Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdma_adc2.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_adc2.Init.MemInc = DMA_MINC_ENABLE;
    hdma_adc2.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    hdma_adc2.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
    hdma_adc2.Init.Mode = DMA_CIRCULAR;
    hdma_adc2.Init.Priority = DMA_PRIORITY_LOW;
    hdma_adc2.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
	
	HAL_DMA_Init(&hdma_adc2);
	
	__HAL_LINKDMA(adcHandle,DMA_Handle,hdma_adc2);
	
	}
}

/**
 * @brief   计算烟雾传感器采样值的平均值
 * @note    需要确保 smoke_buf[] 数据有效，SMOKE_BUF_LEN > 0
 * @retval  平均值（无单位）
 */
uint16_t smoke_val(void)
{
	
	uint32_t sum=0;
	
	for (int i = 0;i<SMOKE_BUF_LEN;i++)
	{
		sum += smoke_buf[i];
	}

	smoke_avg = sum / SMOKE_BUF_LEN;
	
	return smoke_avg;
	
//	if (smoke_avg > SMOKE_THRESHOLD)
//    {
//        printf("smoke vag =%u, The data is abnormal.\n",smoke_avg);  // 超标
//    }
//    else
//    {
//        printf("smoke vag =%u,The data is normal\n",smoke_avg);;  // 正常
//    }
}



/*
基本流程
初始化

启动
	启动ADC+DMA采样
	HAL_ADC_Start_DMA(&hadc2, (uint32_t*)smoke_buf, SMOKE_BUF_LEN);
	// 停止 ADC + DMA
	HAL_ADC_Stop_DMA(&hadc2);
计算平均值


判断浓度是否超标

输出到串口和lcd屏幕





*/
