#include "tim.h"

TIM_HandleTypeDef htim2;

// 运行秒数，由 TIM2 中断每秒加 1；volatile 表示它会在中断里被修改
volatile unsigned runSeconds = 0;

// TIM2 初始化：每 1 秒产生一次更新中断
void MX_TIM2_Init(void)
{
    __HAL_RCC_TIM2_CLK_ENABLE();

    // TIM2 时钟为 72 MHz：先 7200 分频得到 10 kHz，再计数 10000 次就是 1 秒
    htim2.Instance = TIM2;
    htim2.Init.Prescaler = 7200 - 1;                    // 预分频：72 MHz / 7200 = 10 kHz
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;        // 向上计数
    htim2.Init.Period = 10000 - 1;                      // 自动重装值：10000 个计数 = 1 秒
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
        Error_Handler();

    __HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_UPDATE);      // 清除更新标志，避免一开中断就进一次
    HAL_NVIC_SetPriority(TIM2_IRQn, 1, 0);              // 设置中断优先级
    HAL_NVIC_EnableIRQ(TIM2_IRQn);                      // 使能 TIM2 中断
    if (HAL_TIM_Base_Start_IT(&htim2) != HAL_OK)        // 启动定时器并开启更新中断
        Error_Handler();
}

// TIM2 每秒溢出一次，HAL 库会调用这个回调函数
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        runSeconds++;
        if (runSeconds >= 86400)    // 满 24 小时（86400 秒）回到 00:00:00
            runSeconds = 0;
    }
}
