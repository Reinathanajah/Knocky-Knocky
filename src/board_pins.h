#ifndef KNOCKY_BOARD_PINS_H
#define KNOCKY_BOARD_PINS_H

#include <stdint.h>

#define KNOCK_INPUT_BIT      2u
#define LED_GREEN_BIT        0u
#define LED_RED_BIT          1u
#define ACTUATOR_LOCK_BIT    2u

#define LED_GREEN_MASK       ((uint8_t)(1u << LED_GREEN_BIT))
#define LED_RED_MASK         ((uint8_t)(1u << LED_RED_BIT))
#define ACTUATOR_LOCK_MASK   ((uint8_t)(1u << ACTUATOR_LOCK_BIT))
#define ACTUATOR_ALL_MASK    ((uint8_t)(LED_GREEN_MASK | LED_RED_MASK | ACTUATOR_LOCK_MASK))

#define LCD_I2C_ADDR_7BIT    0x27u
#define LCD_COLS             20u
#define LCD_ROWS             4u

#define KNOCK_DEBOUNCE_SHIFT    5u
#define KNOCK_DEBOUNCE_MS       (1u << KNOCK_DEBOUNCE_SHIFT)
#define KNOCK_TIMEOUT_SHIFT     11u
#define KNOCK_TIMEOUT_MS        (1u << KNOCK_TIMEOUT_SHIFT)
#define FEEDBACK_HOLD_SHIFT     11u
#define FEEDBACK_HOLD_MS        (1u << FEEDBACK_HOLD_SHIFT)

#endif
