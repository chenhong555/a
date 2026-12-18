#include "usart.h"

UART_HandleTypeDef huart1;

// USART1 初始化：PA9 发送，PA10 接收，115200 bit/s，8 位数据，无校验，1 位停止位
void MX_USART1_UART_Init(void)
{
    GPIO_InitTypeDef pin = {0};

    __HAL_RCC_USART1_CLK_ENABLE();

    // PA9 = TX，复用推挽输出
    pin.Pin = GPIO_PIN_9;
    pin.Mode = GPIO_MODE_AF_PP;
    pin.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &pin);

    // PA10 = RX，上拉输入
    pin.Pin = GPIO_PIN_10;
    pin.Mode = GPIO_MODE_INPUT;
    pin.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &pin);

    huart1.Instance = USART1;
    huart1.Init.BaudRate = 115200;                      // 波特率 115200
    huart1.Init.WordLength = UART_WORDLENGTH_8B;        // 8 位数据
    huart1.Init.StopBits = UART_STOPBITS_1;             // 1 位停止位
    huart1.Init.Parity = UART_PARITY_NONE;              // 无校验
    huart1.Init.Mode = UART_MODE_TX_RX;                 // 收发模式
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;        // 不使用硬件流控
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart1) != HAL_OK)
        Error_Handler();
}
