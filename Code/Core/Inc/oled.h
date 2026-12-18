#ifndef OLED_H
#define OLED_H
#include "main.h"
void OLED_Init(void);
void OLED_Line(unsigned page, const char *text, unsigned big, unsigned reverse);
void OLED_Refresh(void);
#endif
