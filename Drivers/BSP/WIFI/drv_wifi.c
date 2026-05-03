#include "drv_wifi.h"
#include "delay.h"
#include "usart.h"

static void wifi_gpio_init()
{

	GPIO_InitTypeDef GPIO_InitStruct = {0};
	__HAL_RCC_GPIOB_CLK_ENABLE();
	GPIO_InitStruct.Pin = GPIO_PIN_0;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;  
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	 

	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
	

	HAL_Delay(100);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
	
}

void wifi_module_hwreset(void)
{
	printf("wifi module,now hwreset it!\n");
	

	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
	

	delay_ms(100);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
}

void DrvInitWifiModule(void)
{
	wifi_gpio_init();
	usart3_init();
	wifi_module_hwreset();
}


char *RecvWifiModuleStr(void)
{
	return (char *)rx_data;
}


void ClearRecvWifiStr(void)
{
	memset(rx_dma_buffer, 0, RX_BUFFER_SIZE);
	memset(rx_data, 0, RX_BUFFER_SIZE);
}


void SendWifiModuleStr(char *str)
{
	 printf("uart send str:%s\n", str);
	 USART3_Send_DMA_String((uint8_t *)str);
}

