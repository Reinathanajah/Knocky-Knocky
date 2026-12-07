#include "hal_i2c_lcd.h"
#include "board_pins.h"

#ifdef __AVR__

#include <avr/io.h>
#include <util/delay.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

/*
 * Standard-mode 100 kHz I2C SCL on ATmega328P at 16 MHz (TWPS = 0 -> prescaler 1):
 *   SCL = F_CPU / (16 + 2 * TWBR)  =>  TWBR = ((F_CPU / 100000) - 16) >> 1 = 72
 */
#define TWI_SCL_HZ          100000UL
#define TWI_TWBR_VAL        ((uint8_t)(((F_CPU / TWI_SCL_HZ) - 16UL) >> 1))
#define TWI_WAIT_LIMIT      (1u << 12) /* 4096-cycle hardware bus guard */

/* PCF8574 I2C LCD backpack control bit positions */
#define PCF_RS_BIT          (1u << 0)
#define PCF_RW_BIT          (1u << 1)
#define PCF_EN_BIT          (1u << 2)
#define PCF_BL_BIT          (1u << 3)

/* HD44780 commands */
#define LCD_CMD_CLEAR       0x01u
#define LCD_CMD_HOME        0x02u
#define LCD_CMD_ENTRY_MODE  0x06u
#define LCD_CMD_DISP_ON     0x0Cu
#define LCD_CMD_FUNC_4BIT   0x28u
#define LCD_CMD_SET_DDRAM   0x80u

static const uint8_t k_row_offsets[LCD_ROWS] = {0x00u, 0x40u, 0x14u, 0x54u};

static uint8_t twi_wait_twint(void) {
    uint16_t guard = TWI_WAIT_LIMIT;
    while (((TWCR & (uint8_t)(1u << TWINT)) == 0u) && (guard > 0u)) {
        guard--;
    }
    return (guard > 0u) ? 1u : 0u;
}

static void twi_write_byte_to_pcf(uint8_t data) {
    /* START condition */
    TWCR = (uint8_t)((1u << TWINT) | (1u << TWSTA) | (1u << TWEN));
    if (!twi_wait_twint()) {
        return;
    }

    /* SLA+W = (7-bit address << 1) | 0 */
    TWDR = (uint8_t)(LCD_I2C_ADDR_7BIT << 1);
    TWCR = (uint8_t)((1u << TWINT) | (1u << TWEN));
    if (!twi_wait_twint()) {
        return;
    }

    /* Payload byte */
    TWDR = data;
    TWCR = (uint8_t)((1u << TWINT) | (1u << TWEN));
    (void)twi_wait_twint();

    /* STOP condition */
    TWCR = (uint8_t)((1u << TWINT) | (1u << TWSTO) | (1u << TWEN));
}

static void lcd_pulse_nibble(uint8_t high_nibble, uint8_t rs_mask) {
    uint8_t bus = (uint8_t)((high_nibble & 0xF0u) | rs_mask | PCF_BL_BIT);
    twi_write_byte_to_pcf((uint8_t)(bus | PCF_EN_BIT));
    _delay_us(1);
    twi_write_byte_to_pcf((uint8_t)(bus & (uint8_t)~PCF_EN_BIT));
    _delay_us(50);
}

static void lcd_send_byte(uint8_t value, uint8_t rs_mask) {
    /* High nibble first, then low nibble shifted left by 4 bits */
    lcd_pulse_nibble((uint8_t)(value & 0xF0u), rs_mask);
    lcd_pulse_nibble((uint8_t)((value << 4) & 0xF0u), rs_mask);
}

static void lcd_cmd(uint8_t cmd) {
    lcd_send_byte(cmd, 0u);
    if ((cmd == LCD_CMD_CLEAR) || (cmd == LCD_CMD_HOME)) {
        _delay_ms(2);
    }
}

static void lcd_set_cursor(uint8_t col, uint8_t row) {
    uint8_t safe_row = (row < LCD_ROWS) ? row : 0u;
    lcd_cmd((uint8_t)(LCD_CMD_SET_DDRAM | (k_row_offsets[safe_row] + col)));
}

static void lcd_print_padded_line(uint8_t row, const char *text) {
    uint8_t col = 0u;
    lcd_set_cursor(0u, row);
    if (text != 0) {
        while ((*text != '\0') && (col < LCD_COLS)) {
            lcd_send_byte((uint8_t)(*text), PCF_RS_BIT);
            text++;
            col++;
        }
    }
    while (col < LCD_COLS) {
        lcd_send_byte((uint8_t)' ', PCF_RS_BIT);
        col++;
    }
}

void hal_i2c_lcd_init(void) {
    /* Enable internal pull-ups on PC4 (SDA) and PC5 (SCL) and configure TWI clock */
    PORTC |= (uint8_t)((1u << PC4) | (1u << PC5));
    TWSR   = 0u;
    TWBR   = TWI_TWBR_VAL;
    TWCR   = (uint8_t)(1u << TWEN);

    _delay_ms(50);

    /* Standard HD44780 4-bit initialization sequence */
    lcd_pulse_nibble(0x30u, 0u);
    _delay_ms(5);
    lcd_pulse_nibble(0x30u, 0u);
    _delay_us(150);
    lcd_pulse_nibble(0x30u, 0u);
    lcd_pulse_nibble(0x20u, 0u);

    lcd_cmd(LCD_CMD_FUNC_4BIT);
    lcd_cmd(LCD_CMD_DISP_ON);
    lcd_cmd(LCD_CMD_CLEAR);
    lcd_cmd(LCD_CMD_ENTRY_MODE);
}

void hal_i2c_lcd_clear(void) {
    lcd_cmd(LCD_CMD_CLEAR);
}

void hal_i2c_lcd_show(const char *line0, const char *line1) {
    lcd_print_padded_line(0u, line0);
    lcd_print_padded_line(1u, line1);
    lcd_print_padded_line(2u, "");
    lcd_print_padded_line(3u, "");
}

#endif /* __AVR__ */
