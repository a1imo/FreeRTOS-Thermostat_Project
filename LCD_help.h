#ifndef LCD_HELP_H_
#define LCD_HELP_H_

#include <Arduino.h>

void LCD_ShowWelcome();
void LCD_PrintLine(uint8_t row, const char text[]);
void LCD_ClearRow(uint8_t row);
void LCD_ClearALL();
void LCD_DisplayTime(uint8_t row, uint16_t seconds);

#endif