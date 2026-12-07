#ifndef KNOCKY_HAL_I2C_LCD_H
#define KNOCKY_HAL_I2C_LCD_H

#include <stdint.h>

void hal_i2c_lcd_init(void);

void hal_i2c_lcd_clear(void);

void hal_i2c_lcd_show(const char *line0, const char *line1);

#endif
