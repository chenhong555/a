#ifndef MAIN_H
#define MAIN_H
#include "stm32f1xx_hal.h"
#include <stdio.h>
#include <string.h>

#define KEY1_Pin GPIO_PIN_0
#define KEY2_Pin GPIO_PIN_1
#define KEY3_Pin GPIO_PIN_10
#define LED_A_Pin GPIO_PIN_12
#define LED_B_Pin GPIO_PIN_13
#define BOARD_LED_Pin GPIO_PIN_13
#define SCL_Pin GPIO_PIN_8
#define SDA_Pin GPIO_PIN_9

void SystemClock_Config(void);
void MX_GPIO_Init(void);
void Error_Handler(void);
#endif
