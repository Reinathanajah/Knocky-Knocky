#ifndef KNOCKY_HAL_UART_H
#define KNOCKY_HAL_UART_H

#include <stdint.h>

#define UART_RX_RING_SIZE  16u
#define UART_RX_RING_MASK  (UART_RX_RING_SIZE - 1u)

void hal_uart_init(void);

uint8_t hal_uart_rx_pop(uint8_t *out_byte);

void hal_uart_tx_byte(uint8_t b);
void hal_uart_tx_str(const char *s);

#endif
