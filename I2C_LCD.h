#ifndef I2C_LCD_H_
#define I2C_LCD_H_

#include <Wire.h>
#include <Arduino.h>

#define LCD_ADDRESS 0x27
#define LCD_BACKLIGHT 0x08
#define LCD_ENABLE    0x04
#define LCD_COMMAND   0
#define LCD_DATA      1

void LCD_SendByte(uint8_t data, uint8_t mode);
void LCD_Cmd(uint8_t cmd);
void LCD_Char(char chr);
void LCD_String(const char *str);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Init(void);

#endif