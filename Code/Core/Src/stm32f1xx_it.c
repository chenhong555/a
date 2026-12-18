#include "main.h"
#include "usart.h"
#include "tim.h"

void SysTick_Handler(void)
{
    HAL_IncTick();
}

void USART1_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart1);
}


void TIM2_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&htim2);
}
