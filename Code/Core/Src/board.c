#include "main.h"

// 板上外部晶振为 8 MHz，锁相环倍频后得到 72 MHz。
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;
    osc.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLMUL = RCC_PLL_MUL9;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();

    // APB1 总线为 36 MHz，挂在上面的定时器仍为 72 MHz。
    clk.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                    RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV2;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2) != HAL_OK) Error_Handler();
    if (SystemCoreClock != 72000000U) Error_Handler();
}

void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef pin = {0};
    __HAL_RCC_AFIO_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    // 两题共用同一块面包板，先把所有低电平点亮的灯熄灭。
    HAL_GPIO_WritePin(GPIOB, LED_A_Pin | LED_B_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOC, BOARD_LED_Pin, GPIO_PIN_SET);
    pin.Mode = GPIO_MODE_OUTPUT_PP;
    pin.Speed = GPIO_SPEED_FREQ_LOW;
    pin.Pin = LED_A_Pin | LED_B_Pin;
    HAL_GPIO_Init(GPIOB, &pin);
    pin.Pin = BOARD_LED_Pin;
    HAL_GPIO_Init(GPIOC, &pin);

    pin.Pin = KEY1_Pin | KEY2_Pin | KEY3_Pin;
    pin.Mode = GPIO_MODE_INPUT;
    pin.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOB, &pin);

    // PB6 只做输入，回环线拔下后由内部下拉保持低电平。
    pin.Pin = GPIO_PIN_6;
    pin.Pull = GPIO_PULLDOWN;
    HAL_GPIO_Init(GPIOB, &pin);
    pin.Pin = GPIO_PIN_1;
    pin.Mode = GPIO_MODE_ANALOG;
    pin.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &pin);

    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);
    pin.Pin = GPIO_PIN_8;
    pin.Mode = GPIO_MODE_OUTPUT_PP;
    HAL_GPIO_Init(GPIOA, &pin);

    HAL_GPIO_WritePin(GPIOB, SCL_Pin | SDA_Pin, GPIO_PIN_SET);
    pin.Pin = SCL_Pin | SDA_Pin;
    pin.Mode = GPIO_MODE_OUTPUT_OD;
    pin.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &pin);
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) { }
}
