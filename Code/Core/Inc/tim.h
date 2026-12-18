#ifndef TIM_H
#define TIM_H
#include "main.h"

extern TIM_HandleTypeDef htim2;
extern volatile unsigned runSeconds;

void MX_TIM2_Init(void);

#endif
