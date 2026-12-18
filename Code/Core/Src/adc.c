#include "adc.h"

ADC_HandleTypeDef hadc1;

// ADC1 初始化：采集 PA1（通道 1）上的电压
void MX_ADC1_Init(void)
{
    ADC_ChannelConfTypeDef channel = {0};

    // ADC 时钟 = PCLK2 / 6 = 72 MHz / 6 = 12 MHz（ADC 时钟不能超过 14 MHz）
    __HAL_RCC_ADC_CONFIG(RCC_ADCPCLK2_DIV6);
    __HAL_RCC_ADC1_CLK_ENABLE();

    hadc1.Instance = ADC1;
    hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;        // 只转换一个通道
    hadc1.Init.ContinuousConvMode = DISABLE;           // 单次转换，每次由程序启动
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;  // 软件触发转换
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;        // 转换结果右对齐
    hadc1.Init.NbrOfConversion = 1;                    // 转换序列长度为 1
    if (HAL_ADC_Init(&hadc1) != HAL_OK)
        Error_Handler();

    // 通道 1 对应 PA1；采样时间选最长，读数更稳定
    channel.Channel = ADC_CHANNEL_1;
    channel.Rank = ADC_REGULAR_RANK_1;
    channel.SamplingTime = ADC_SAMPLETIME_239CYCLES_5;
    if (HAL_ADC_ConfigChannel(&hadc1, &channel) != HAL_OK)
        Error_Handler();

    // 上电后先做一次 ADC 自校准
    if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK)
        Error_Handler();
}
