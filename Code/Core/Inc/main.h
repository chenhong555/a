#ifndef MAIN_H
#define MAIN_H
#include "stm32f1xx_hal.h"
#include <stdio.h>
#include <string.h>

// 引脚定义，和题目硬件资源表一一对应
#define LED1_GPIO_Port GPIOC
#define LED1_Pin GPIO_PIN_13        // 板载 LED1，低电平点亮
#define LED2_GPIO_Port GPIOB
#define LED2_Pin GPIO_PIN_12        // LED2，低电平点亮
#define KEY1_GPIO_Port GPIOB
#define KEY1_Pin GPIO_PIN_0         // KEY1，上拉输入，按下为低电平
#define KEY2_GPIO_Port GPIOB
#define KEY2_Pin GPIO_PIN_1         // KEY2，本题不用，按题目要求配置为上拉输入
#define OLED_SCL_GPIO_Port GPIOB
#define OLED_SCL_Pin GPIO_PIN_8     // OLED 时钟线 SCL
#define OLED_SDA_GPIO_Port GPIOB
#define OLED_SDA_Pin GPIO_PIN_9     // OLED 数据线 SDA

void SystemClock_Config(void);
void MX_GPIO_Init(void);
void Error_Handler(void);

#endif
