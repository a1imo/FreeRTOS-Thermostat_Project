#include "LCD_help.h"
#include "I2C_LCD.h"

void LCD_ShowWelcome() {
    LCD_SetCursor(0, 0);
    LCD_String("Hello, CPE360!");

    LCD_SetCursor(1, 0);
    LCD_String("I2C LCD Ready");
}

void LCD_PrintLine(uint8_t row, const char text[]) {
    LCD_SetCursor(row, 0);
    LCD_String(text);
}

void LCD_ClearRow(uint8_t row) {
    LCD_SetCursor(row, 0);
    LCD_String("                ");
}

void LCD_ClearALL(){
    LCD_ClearRow(0);
    LCD_ClearRow(1);
}

void LCD_DisplayTime(uint8_t row, uint16_t seconds) {
    if (seconds > 3599) seconds = 0;
    if (seconds < 0) seconds = 3599;

    uint8_t mins = seconds / 60;
    uint8_t secs = seconds % 60;
    char time_str[6];
    
    time_str[0] = '0' + (mins / 10);
    time_str[1] = '0' + (mins % 10);
    time_str[2] = ':';
    time_str[3] = '0' + (secs / 10);
    time_str[4] = '0' + (secs % 10);
    time_str[5] = '\0';

    
    LCD_SetCursor(row, 0);
    LCD_String(time_str);
}