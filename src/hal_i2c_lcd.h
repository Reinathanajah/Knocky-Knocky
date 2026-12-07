#ifndef KNOCKY_HAL_I2C_LCD_H
#define KNOCKY_HAL_I2C_LCD_H

#include <stdint.h>

/* Bare-metal AVR TWI (I2C) at 100 kHz + PCF8574 20x4 LCD initialization */
void hal_i2c_lcd_init(void);

/* Clear LCD and return cursor home */
void hal_i2c_lcd_clear(void);

/* Print two lines on the 20x4 I2C LCD (row 0 and row 1, auto-clearing unused lines) */
void hal_i2c_lcd_show(const char *line0, const char *line1);

#endif /* KNOCKY_HAL_I2C_LCD_H */
