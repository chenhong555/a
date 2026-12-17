#include "usart.h"

UART_HandleTypeDef huart1;

void MX_USART1_UART_Init(void)
{
    GPIO_InitTypeDef pin = {0};
    __HAL_RCC_USART1_CLK_ENABLE();
    // 使用默认映射 PA9 和 PA10，PB6 留给回环输入。

    pin.Pin = GPIO_PIN_9;               // STM32 发送 → USB 转 TTL 的 RXD
    pin.Mode = GPIO_MODE_AF_PP;
    pin.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &pin);
    pin.Pin = GPIO_PIN_10;               // STM32 接收 ← USB 转 TTL 的 TXD
    pin.Mode = GPIO_MODE_INPUT;
    pin.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &pin);

    huart1.Instance = USART1;
    huart1.Init.BaudRate = 115200;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart1) != HAL_OK) Error_Handler();

    HAL_NVIC_SetPriority(USART1_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
}

// HAL 的中断发送会在函数返回后继续读取数据，所以缓冲区要一直有效。
void Serial_Send(const char *text)
{
    static char buffer[64];
    if (huart1.gState != HAL_UART_STATE_READY) return;
    size_t n = strlen(text);
    if (n >= sizeof buffer) return;
    memcpy(buffer, text, n);
    if (HAL_UART_Transmit_IT(&huart1, (uint8_t *)buffer, n) != HAL_OK)
        Error_Handler();
}
