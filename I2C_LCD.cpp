#include "I2C_LCD.h"

void LCD_SendByte(uint8_t data, uint8_t mode) {
    uint8_t high = data & 0xF0;
    uint8_t low = (data << 4) & 0xF0;

    Wire.beginTransmission(LCD_ADDRESS);
    Wire.write(high | LCD_BACKLIGHT | mode | LCD_ENABLE);
    Wire.write(high | LCD_BACKLIGHT | mode);
    Wire.write(low | LCD_BACKLIGHT | mode | LCD_ENABLE);
    Wire.write(low | LCD_BACKLIGHT | mode);
    Wire.endTransmission();
    
    delayMicroseconds(50);
}

void LCD_Cmd(uint8_t cmd) {
    LCD_SendByte(cmd, LCD_COMMAND);
}

void LCD_Char(char chr) {
    LCD_SendByte(chr, LCD_DATA);
}

void LCD_String(const char *str) {
    while (*str) {
        LCD_Char(*str++);
    }
}

void LCD_SetCursor(uint8_t row, uint8_t col) {
    uint8_t addr;
    addr = (row == 0) ? 0x00 : 0x40;
    LCD_Cmd(0x80 + addr + col);
}

void LCD_Init(void) {
    delay(50);
    LCD_Cmd(0x33);
    LCD_Cmd(0x32);
    LCD_Cmd(0x28);
    LCD_Cmd(0x0C);
    LCD_Cmd(0x06);
    LCD_Cmd(0x01);
    delay(2);
}