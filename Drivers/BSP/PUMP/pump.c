#include "pump.h"



void pump_gpio_init()
{
	__HAL_RCC_GPIOF_CLK_ENABLE();  // 使能 GPIOF 时钟

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;    // 推挽输出
    GPIO_InitStruct.Pull = GPIO_NOPULL;            // 无上拉下拉
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;   // 低速输出

    HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);
}

void pump_on()
{
	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_9, GPIO_PIN_SET);
}


void pump_off()
{
	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_9, GPIO_PIN_RESET);
}