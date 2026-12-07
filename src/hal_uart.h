#ifndef KNOCKY_HAL_UART_H
#define KNOCKY_HAL_UART_H

#include <stdint.h>

#define UART_RX_RING_SIZE  16u
#define UART_RX_RING_MASK  (UART_RX_RING_SIZE - 1u)

/* Bare-metal USART0 initialization: 115200 bps, 8N1, interrupt-driven RX */
void hal_uart_init(void);

/* Non-blocking pop of next received byte (returns 1 if byte available) */
uint8_t hal_uart_rx_pop(uint8_t *out_byte);

/* Polling TX helpers (non-allocating) */
void hal_uart_tx_byte(uint8_t b);
void hal_uart_tx_str(const char *s);

#endif /* KNOCKY_HAL_UART_H */
