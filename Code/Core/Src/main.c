// A 题：旋钮调电压，左键控制板载灯，PB12 超压闪烁。
#include "main.h"
#include "adc.h"
#include "oled.h"
#include "usart.h"
#include "tim.h"

// Watch 里看 adcValue、volt、alarm 和 runSeconds。
volatile unsigned adcValue;
volatile unsigned volt;  // 单位是 0.01 V，165 就是 1.65 V
volatile unsigned alarm;
static uint32_t alarmStart;

static void Key_Scan(uint32_t now);
static void ShowVoltage(uint32_t now);
static void ShowTime(unsigned sec, int send);

int main(void)
{
    SystemCoreClockUpdate();
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_ADC1_Init();
    MX_USART1_UART_Init();
    MX_TIM2_Init();
    OLED_Init();

    OLED_Line(0, "STM32 EXAM", 1, 0);
    OLED_Line(2, "Volt: 0.00V", 1, 0);
    ShowTime(0, 0);
    uint32_t sampleTime = HAL_GetTick();
    unsigned lastSecond = 0;

    while (1)
    {
        uint32_t now = HAL_GetTick();
        // 第 1 步：松开左键时切换板载灯。
        Key_Scan(now);

        // 第 2 步：每 100 ms 采样一次，更新电压和报警状态。
        if (now - sampleTime >= 100)
        {
            sampleTime = now;
            ShowVoltage(now);
        }

        // 第 3 步：亮 250 ms，灭 250 ms，一秒正好两个周期。
        if (alarm && (now - alarmStart) % 500 < 250)
            HAL_GPIO_WritePin(GPIOB, LED_A_Pin, GPIO_PIN_RESET);
        else
            HAL_GPIO_WritePin(GPIOB, LED_A_Pin, GPIO_PIN_SET);

        // 第 4 步：TIM2 每秒通知一次，显示与上报用同一份时间。
        unsigned sec = runSeconds;
        if (sec != lastSecond)
        {
            lastSecond = sec;
            ShowTime(sec, 1);
        }
        OLED_Refresh();
    }
}

// 按下和松开都稳定 25 ms 才算有效。只在松开时翻转一次。
static void Key_Scan(uint32_t now)
{
    static int last, stable;
    static uint32_t changeTime;
    int pressed = HAL_GPIO_ReadPin(GPIOB, KEY1_Pin) == GPIO_PIN_RESET;
    if (pressed != last)
    {
        last = pressed;
        changeTime = now;
    }
    if (pressed != stable && now - changeTime >= 25)
    {
        stable = pressed;
        if (!stable) HAL_GPIO_TogglePin(GPIOC, BOARD_LED_Pin);
    }
}

static void ShowVoltage(uint32_t now)
{
    char line[32];
    adcValue = ADC_Read();
    // V = ADC × 3.3 / 4096。先乘 100，除以前加半个分母实现四舍五入。
    volt = (adcValue * 330U + 2048U) / 4096U;
    snprintf(line, sizeof line, "Volt: %u.%02uV", volt / 100, volt % 100);
    OLED_Line(2, line, 1, 0);

    // 阈值用原始值比较，以免显示时的四舍五入改变判断。
    unsigned over = adcValue * 33U > 25U * 4096U;
    if (over && !alarm) alarmStart = now;
    alarm = over;
    OLED_Line(6, alarm ? "!! ALARM !!" : "", 1, 0);
}

static void ShowTime(unsigned sec, int send)
{
    char line[48];
    unsigned h = sec / 3600;
    unsigned m = sec / 60 % 60;
    unsigned s = sec % 60;
    snprintf(line, sizeof line, "Time: %02u:%02u:%02u", h, m, s);
    OLED_Line(4, line, 1, 0);
    if (send)
    {
        snprintf(line, sizeof line, "V=%u.%02u,T=%02u:%02u:%02u\r\n",
                 volt / 100, volt % 100, h, m, s);
        Serial_Send(line);
    }
}

