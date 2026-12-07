#include <stdint.h>

#ifdef __AVR__
#include <avr/interrupt.h>
#endif

#include "board_pins.h"
#include "hal_timer.h"
#include "hal_uart.h"
#include "hal_i2c_lcd.h"
#include "knock_fsm.h"

int main(void) {
    KnockFsmContext fsm;
    KnockIoOps io = {
        hal_i2c_lcd_show,
        hal_uart_tx_str,
        hal_actuators_set,
        hal_knock_flush
    };

    hal_actuators_init();
    hal_uart_init();
    hal_i2c_lcd_init();
    hal_timer_and_knock_init();

#ifdef __AVR__
    sei();
#endif

    knock_fsm_init(&fsm, io, hal_millis());

    for (;;) {
        uint8_t rx_byte = 0u;
        uint32_t knock_ts = 0u;
        uint32_t now = hal_millis();

        /* Non-blocking UART RX poll with XOR guard */
        while (hal_uart_rx_pop(&rx_byte) != 0u) {
            knock_fsm_on_serial_byte(&fsm, rx_byte, now);
        }

        /* Non-blocking debounced knock timestamp consumer */
        while (hal_knock_pop(&knock_ts) != 0u) {
            knock_fsm_on_knock(&fsm, knock_ts);
        }

        /* Non-blocking Timer1 timeout and actuator hold tick */
        knock_fsm_tick(&fsm, hal_millis());
    }

    return 0;
}
