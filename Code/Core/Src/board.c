#include "main.h"

// 系统时钟配置：外部 8 MHz 晶振，经 PLL 倍频到 72 MHz
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    // 打开外部晶振 HSE；PLL 时钟源选 HSE，倍频 ×9：8 MHz × 9 = 72 MHz
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;
    osc.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLMUL = RCC_PLL_MUL9;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK)
        Error_Handler();

    // 系统时钟选 PLL 输出 72 MHz；AHB 不分频；APB1 二分频为 36 MHz；APB2 不分频为 72 MHz
    clk.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                    RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV2;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    // Flash 等待周期设为 2（72 MHz 下必须）
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2) != HAL_OK)
        Error_Handler();
}

// GPIO 初始化：按题目硬件资源表配置 LED、按键、ADC 输入和 OLED 的 I2C 引脚
void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef pin = {0};

    // 打开 GPIOA、GPIOB、GPIOC 时钟
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    // LED1(PC13)、LED2(PB12)：推挽输出，低电平点亮
    // 先把输出置高，保证上电时两个灯都是熄灭的
    HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET);
    pin.Mode = GPIO_MODE_OUTPUT_PP;
    pin.Speed = GPIO_SPEED_FREQ_LOW;
    pin.Pin = LED1_Pin;
    HAL_GPIO_Init(LED1_GPIO_Port, &pin);
    pin.Pin = LED2_Pin;
    HAL_GPIO_Init(LED2_GPIO_Port, &pin);

    // KEY1(PB0)、KEY2(PB1)：上拉输入，按下为低电平
    pin.Mode = GPIO_MODE_INPUT;
    pin.Pull = GPIO_PULLUP;
    pin.Pin = KEY1_Pin | KEY2_Pin;
    HAL_GPIO_Init(GPIOB, &pin);

    // PA1：ADC1 通道 1 的模拟输入
    pin.Mode = GPIO_MODE_ANALOG;
    pin.Pull = GPIO_NOPULL;
    pin.Pin = GPIO_PIN_1;
    HAL_GPIO_Init(GPIOA, &pin);

    // OLED 软件 I2C：PB8 = SCL，PB9 = SDA，开漏输出，先释放为高电平
    HAL_GPIO_WritePin(OLED_SCL_GPIO_Port, OLED_SCL_Pin | OLED_SDA_Pin, GPIO_PIN_SET);
    pin.Mode = GPIO_MODE_OUTPUT_OD;
    pin.Pull = GPIO_NOPULL;
    pin.Speed = GPIO_SPEED_FREQ_HIGH;
    pin.Pin = OLED_SCL_Pin | OLED_SDA_Pin;
    HAL_GPIO_Init(OLED_SCL_GPIO_Port, &pin);
}

// 初始化出错时停在这里，方便调试时发现错误
void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}
