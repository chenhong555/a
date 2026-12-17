#ifndef STM32F1XX_HAL_CONF_H
#define STM32F1XX_HAL_CONF_H

#define HAL_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_RCC_MODULE_ENABLED
#define HAL_CORTEX_MODULE_ENABLED
#define HAL_FLASH_MODULE_ENABLED
#define HAL_DMA_MODULE_ENABLED
#define HAL_UART_MODULE_ENABLED
#define HAL_TIM_MODULE_ENABLED
#define HAL_ADC_MODULE_ENABLED

#define HSE_VALUE 8000000u
#define LSE_VALUE 32768u
#define LSI_VALUE 40000u
#define HSI_VALUE 8000000u
#define HSE_STARTUP_TIMEOUT 100u
#define LSE_STARTUP_TIMEOUT 5000u

#define TICK_INT_PRIORITY 15u
#define PREFETCH_ENABLE   1u

#include "stm32f1xx_hal_rcc.h"
#include "stm32f1xx_hal_gpio.h"
#include "stm32f1xx_hal_cortex.h"
#include "stm32f1xx_hal_flash.h"
#include "stm32f1xx_hal_dma.h"

#include "stm32f1xx_hal_adc.h"
#include "stm32f1xx_hal_tim.h"
#include "stm32f1xx_hal_uart.h"
#define assert_param(expression) ((void)0U)

#endif



