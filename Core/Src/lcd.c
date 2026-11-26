#include "lcd.h"

/* PCF8574 backpack bit mapping (standard modules):
 * P0 = RS, P1 = RW, P2 = EN, P3 = Backlight, P4..P7 = D4..D7 */
#define LCD_RS   0x01U
#define LCD_EN   0x04U
#define LCD_BL   0x08U

static uint8_t lcd_addr7 = 0;          /* 7-bit address, 0 = not found */
static const uint8_t lcd_bl = LCD_BL;  /* backlight always on */

/* Send one nibble. EN high then low go out in a single I2C transaction. */
static HAL_StatusTypeDef lcd_send_nibble(uint8_t nibble, uint8_t rs)
{
    uint8_t d = (uint8_t)(((nibble & 0x0FU) << 4) | lcd_bl | (rs ? LCD_RS : 0U));
    uint8_t buf[2] = { (uint8_t)(d | LCD_EN), d };

    return HAL_I2C_Master_Transmit(&LCD_I2C_HANDLE,
                                   (uint16_t)(lcd_addr7 << 1),
                                   buf, 2, 50);
}

static void lcd_send_byte(uint8_t value, uint8_t rs)
{
    lcd_send_nibble(value >> 4, rs);
    lcd_send_nibble(value & 0x0FU, rs);
}

HAL_StatusTypeDef LCD_Init(void)
{
    lcd_addr7 = 0;

    /* Find the backpack on the bus */
#if LCD_I2C_ADDR != 0
    if (HAL_I2C_IsDeviceReady(&LCD_I2C_HANDLE,
                              (uint16_t)(LCD_I2C_ADDR << 1), 2, 20) == HAL_OK)
    {
        lcd_addr7 = LCD_I2C_ADDR;
    }
#else
    for (uint8_t a = 0x20; a <= 0x3F; a++)
    {
        if (HAL_I2C_IsDeviceReady(&LCD_I2C_HANDLE,
                                  (uint16_t)(a << 1), 2, 10) == HAL_OK)
        {
            lcd_addr7 = a;
            break;
        }
    }
#endif

    if (lcd_addr7 == 0)
    {
        return HAL_ERROR;
    }

    /* HD44780 4-bit initialisation sequence */
    HAL_Delay(50);
    lcd_send_nibble(0x03, 0); HAL_Delay(5);
    lcd_send_nibble(0x03, 0); HAL_Delay(1);
    lcd_send_nibble(0x03, 0); HAL_Delay(1);
    lcd_send_nibble(0x02, 0); HAL_Delay(1);   /* switch to 4-bit mode */

    lcd_send_byte(0x28, 0);   /* 4-bit, 2 lines, 5x8 font */
    lcd_send_byte(0x08, 0);   /* display off */
    lcd_send_byte(0x01, 0);   /* clear */
    HAL_Delay(2);
    lcd_send_byte(0x06, 0);   /* entry mode: increment, no shift */
    lcd_send_byte(0x0C, 0);   /* display on, cursor off */

    return HAL_OK;
}

void LCD_Clear(void)
{
    lcd_send_byte(0x01, 0);
    HAL_Delay(2);
}

void LCD_SetCursor(uint8_t row, uint8_t col)
{
    static const uint8_t row_offset[4] = { 0x00, 0x40, 0x14, 0x54 };

    if (row >= LCD_ROWS) row = LCD_ROWS - 1;
    if (col >= LCD_COLS) col = LCD_COLS - 1;

    lcd_send_byte((uint8_t)(0x80U | (row_offset[row] + col)), 0);
}

void LCD_Print(const char *str)
{
    while (*str)
    {
        lcd_send_byte((uint8_t)*str++, 1);
    }
}

uint8_t LCD_GetAddress(void)
{
    return lcd_addr7;
}
