#ifndef KNOCKY_BOARD_PINS_H
#define KNOCKY_BOARD_PINS_H

#include <stdint.h>

/*
 * ATmega328P (Arduino Uno, 16 MHz) Bare-Metal Pin Mapping
 *
 * Input:
 *   PD2 (D2 / INT0) : Knock sensor / pushbutton (active-low with internal pull-up)
 *   PD0 (D0 / RXD)  : Hardware USART0 RX (Serial Monitor pattern select '1' or '2')
 *   PD1 (D1 / TXD)  : Hardware USART0 TX (Status telemetry)
 *
 * Actuators & Indicators:
 *   PB0 (D8)        : Green LED (pattern verified indicator)
 *   PB1 (D9)        : Red LED (wrong pattern or timeout indicator)
 *   PB2 (D10)       : Door lock solenoid / relay actuator (active-high unlock pulse)
 *
 * I2C Bus (Hardware TWI):
 *   PC4 (A4 / SDA)  : PCF8574 I2C LCD 20x4 (7-bit address 0x27)
 *   PC5 (A5 / SCL)  : PCF8574 I2C LCD 20x4 clock line
 */

#define KNOCK_INPUT_BIT      2u  /* PD2 (INT0) */
#define LED_GREEN_BIT        0u  /* PB0 (D8)   */
#define LED_RED_BIT          1u  /* PB1 (D9)   */
#define ACTUATOR_LOCK_BIT    2u  /* PB2 (D10)  */

#define LED_GREEN_MASK       ((uint8_t)(1u << LED_GREEN_BIT))
#define LED_RED_MASK         ((uint8_t)(1u << LED_RED_BIT))
#define ACTUATOR_LOCK_MASK   ((uint8_t)(1u << ACTUATOR_LOCK_BIT))
#define ACTUATOR_ALL_MASK    ((uint8_t)(LED_GREEN_MASK | LED_RED_MASK | ACTUATOR_LOCK_MASK))

#define LCD_I2C_ADDR_7BIT    0x27u
#define LCD_COLS             20u
#define LCD_ROWS             4u

/* Power-of-two timing constants expressed with bit shifts (ms) */
#define KNOCK_DEBOUNCE_SHIFT    5u                       /* 1 << 5  = 32 ms   */
#define KNOCK_DEBOUNCE_MS       (1u << KNOCK_DEBOUNCE_SHIFT)
#define KNOCK_TIMEOUT_SHIFT     11u                      /* 1 << 11 = 2048 ms */
#define KNOCK_TIMEOUT_MS        (1u << KNOCK_TIMEOUT_SHIFT)
#define FEEDBACK_HOLD_SHIFT     11u                      /* 1 << 11 = 2048 ms */
#define FEEDBACK_HOLD_MS        (1u << FEEDBACK_HOLD_SHIFT)

#endif /* KNOCKY_BOARD_PINS_H */
