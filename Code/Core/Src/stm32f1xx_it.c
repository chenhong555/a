#include "main.h"
#include "tim.h"

// SysTick 每 1 ms 中断一次，HAL_GetTick() 和 HAL_Delay() 靠它计时
void SysTick_Handler(void)
{
    HAL_IncTick();
}

// TIM2 中断：每秒进入一次，HAL_TIM_IRQHandler 会调用 tim.c 里的回调函数
void TIM2_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&htim2);
}
