#include "adc.h"

ADC_HandleTypeDef hadc1;

void MX_ADC1_Init(void)
{
    ADC_ChannelConfTypeDef channel = {0};
    __HAL_RCC_ADC_CONFIG(RCC_ADCPCLK2_DIV6);  // 72 / 6 = 12 MHz
    __HAL_RCC_ADC1_CLK_ENABLE();

    hadc1.Instance = ADC1;
    hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;   // 只用一个通道
    hadc1.Init.ContinuousConvMode = DISABLE;      // 每次启动只读一次
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion = 1;
    if (HAL_ADC_Init(&hadc1) != HAL_OK) Error_Handler();

    channel.Channel = ADC_CHANNEL_1;              // 通道 1 对应 PA1
    channel.Rank = ADC_REGULAR_RANK_1;
    channel.SamplingTime = ADC_SAMPLETIME_239CYCLES_5;
    if (HAL_ADC_ConfigChannel(&hadc1, &channel) != HAL_OK) Error_Handler();
    if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK) Error_Handler();
}

// PA1 只采集一路，连续取 8 个值求平均，减小末位跳动。
unsigned ADC_Read(void)
{
    unsigned sum = 0;
    for (int i = 0; i < 8; i++)
    {
        if (HAL_ADC_Start(&hadc1) != HAL_OK) Error_Handler();
        if (HAL_ADC_PollForConversion(&hadc1, 2) != HAL_OK) Error_Handler();
        sum += HAL_ADC_GetValue(&hadc1);
    }
    return (sum + 4) / 8;
}
