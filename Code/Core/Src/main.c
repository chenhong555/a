// A 题：简易数字电压监测仪
// 功能：采集 PA1 电压并显示，TIM2 计时，KEY1 控制 LED1，
//       串口每秒上报，电压超过 2.50 V 时 LED2 闪烁并显示报警。
#include "main.h"
#include "adc.h"
#include "oled.h"
#include "tim.h"
#include "usart.h"

int main(void)
{
    char text[32];              // 格式化字符串用的缓冲区（题目要求不小于 32 字节）
    unsigned adcValue = 0;      // ADC 原始值，范围 0~4095
    unsigned voltage = 0;       // 电压值，单位 0.01 V，例如 165 表示 1.65 V
    uint32_t lastSampleTime;    // 上次采样电压的时刻（毫秒）
    unsigned lastSecond = 0;    // 上次刷新时间/上报的秒数
    int led1On = 0;             // LED1 状态：0 熄灭，1 点亮（上电初始熄灭）
    int keyLast = 0;            // 上一次读到的 KEY1 状态：0 松开，1 按下
    int keyStable = 0;          // 消抖后的 KEY1 状态
    uint32_t keyChangeTime = 0; // KEY1 状态最后一次变化的时刻（毫秒）
    int alarm = 0;              // 是否处于报警状态：0 否，1 是
    uint32_t alarmStart = 0;    // 进入报警状态的时刻（毫秒）

    // ---------------- 初始化各外设 ----------------
    HAL_Init();                 // 初始化 HAL 库，SysTick 配置为 1 ms 中断一次
    SystemClock_Config();       // 系统时钟配置为 72 MHz
    MX_GPIO_Init();             // LED、按键、OLED 引脚
    MX_ADC1_Init();             // ADC1 通道 1（PA1）
    MX_USART1_UART_Init();      // USART1：115200，8N1
    OLED_Init();                // OLED 初始化并清屏
    MX_TIM2_Init();             // TIM2：每 1 秒产生一次中断

    // ---------------- 上电界面 ----------------
    OLED_ShowString(0, "STM32 EXAM");       // 第 1 行，y = 0
    OLED_ShowString(2, "Volt: 0.00V");      // 第 2 行，y = 16
    OLED_ShowString(4, "Time: 00:00:00");   // 第 3 行，y = 32

    lastSampleTime = HAL_GetTick();

    while (1)
    {
        uint32_t now = HAL_GetTick();   // 当前毫秒数

        // ---------- 1. 按键 KEY1：消抖，每完成一次“按下—松开”翻转一次 LED1 ----------
        int keyNow = (HAL_GPIO_ReadPin(KEY1_GPIO_Port, KEY1_Pin) == GPIO_PIN_RESET);
        if (keyNow != keyLast)
        {
            keyLast = keyNow;           // 记录按键状态变化，重新开始计时
            keyChangeTime = now;
        }
        // 状态保持 20 ms 不变才认为稳定，这样抖动不会被当成多次按键
        if (keyNow != keyStable && now - keyChangeTime >= 20)
        {
            keyStable = keyNow;
            if (keyStable == 0)         // 只在松开时翻转，长按不放不会连续翻转
            {
                led1On = !led1On;
                HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin,
                                  led1On ? GPIO_PIN_RESET : GPIO_PIN_SET);
            }
        }

        // ---------- 2. 每 100 ms 采样一次电压，刷新第 2 行和报警状态 ----------
        if (now - lastSampleTime >= 100)
        {
            lastSampleTime = now;

            // 启动一次 ADC 转换，等待转换完成，读出 12 位结果
            HAL_ADC_Start(&hadc1);
            HAL_ADC_PollForConversion(&hadc1, 10);
            adcValue = HAL_ADC_GetValue(&hadc1);

            // 电压换算：V = ADC × 3.3 / 4096
            // 这里直接换算成以 0.01 V 为单位的整数：ADC × 330 / 4096
            // 加 2048 是为了四舍五入（4096 的一半是 2048）
            voltage = (adcValue * 330U + 2048U) / 4096U;

            // 显示 "Volt: X.XXV"：%u 输出整数部分，%02u 输出两位小数部分
            snprintf(text, sizeof text, "Volt: %u.%02uV", voltage / 100, voltage % 100);
            OLED_ShowString(2, text);

            // 超压判断：ADC × 3.3 / 4096 > 2.50
            // 两边同乘 10 得 ADC × 33 > 25 × 4096，全部用整数比较
            if (adcValue * 33U > 25U * 4096U)
            {
                if (alarm == 0)
                {
                    alarm = 1;
                    alarmStart = now;                   // 记录进入报警的时刻
                    OLED_ShowString(6, "!! ALARM !!");  // 第 4 行，y = 48
                }
            }
            else
            {
                if (alarm == 1)
                {
                    alarm = 0;
                    OLED_ShowString(6, "");             // 退出报警，清空第 4 行
                }
            }
        }

        // ---------- 3. 报警时 LED2 以 2 Hz 闪烁：亮 250 ms、灭 250 ms ----------
        if (alarm == 1 && (now - alarmStart) % 500 < 250)
            HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);  // 低电平点亮
        else
            HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET);    // 熄灭

        // ---------- 4. 每秒刷新运行时间，并通过串口上报一帧 ----------
        unsigned seconds = runSeconds;  // TIM2 中断每秒把它加 1
        if (seconds != lastSecond)
        {
            lastSecond = seconds;

            unsigned hour = seconds / 3600;         // 时
            unsigned minute = seconds / 60 % 60;    // 分
            unsigned second = seconds % 60;         // 秒

            // 第 3 行显示 "Time: HH:MM:SS"
            snprintf(text, sizeof text, "Time: %02u:%02u:%02u", hour, minute, second);
            OLED_ShowString(4, text);

            // 串口发送 "V=1.65,T=00:00:05\r\n"
            snprintf(text, sizeof text, "V=%u.%02u,T=%02u:%02u:%02u\r\n",
                     voltage / 100, voltage % 100, hour, minute, second);
            HAL_UART_Transmit(&huart1, (uint8_t *)text, (uint16_t)strlen(text), 100);
        }
    }
}
