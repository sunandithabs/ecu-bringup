#ifndef SSD1306_H
#define SSD1306_H
#include "main.h"
#include <string.h>
#define Black 0
#define White 1
#define Font_11x18 2   /* 5x7 font at scale 2 => 12px per char */
void ssd1306_Init(void);
void ssd1306_Cmd(uint8_t c);
void ssd1306_Fill(uint8_t c);
void ssd1306_SetCursor(int16_t x, int16_t y);
void ssd1306_WriteString(const char *s, int scale, uint8_t color);
void ssd1306_UpdateScreen(void);
#endif
