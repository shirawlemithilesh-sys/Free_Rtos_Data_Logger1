#ifndef LCD_H
#define LCD_H

#include "main.h"
#include "i2c.h"

/* ---- Edit these to match your setup ---- */
#define LCD_I2C_HANDLE   hi2c1   /* the I2C handle your LCD is wired to */
#define LCD_I2C_ADDR     0       /* 7-bit address, or 0 = auto-detect (0x20-0x3F) */
#define LCD_COLS         16
#define LCD_ROWS         2

/* Returns HAL_OK if the LCD answered on the I2C bus, HAL_ERROR if not found */
HAL_StatusTypeDef LCD_Init(void);

void    LCD_Clear(void);
void    LCD_SetCursor(uint8_t row, uint8_t col);
void    LCD_Print(const char *str);

/* 7-bit I2C address that was found (0 if none) */
uint8_t LCD_GetAddress(void);

#endif
