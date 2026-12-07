#include "hal_uart.h"

#ifdef __AVR__

#include <avr/io.h>
#include <avr/interrupt.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

/*
 * Double-speed asynchronous USART0 (U2X0 = 1) at 16 MHz for 115200 bps:
 *   UBRR = ((F_CPU >> 3) / BAUD) - 1 = (2,000,000 / 115,200) - 1 = 16 (2.1% err, standard Uno rate)
 */
#define UART_BAUD_RATE  115200UL
#define UART_UBRR_VAL   ((uint16_t)(((F_CPU >> 3) + (UART_BAUD_RATE >> 1)) / UART_BAUD_RATE - 1UL))

static volatile uint8_t g_uart_rx_buf[UART_RX_RING_SIZE];
static volatile uint8_t g_uart_rx_head = 0u;
static volatile uint8_t g_uart_rx_tail = 0u;

ISR(USART_RX_vect) {
    /* Read status before UDR0 to catch frame/overrun errors without stalling */
    uint8_t status = UCSR0A;
    uint8_t data   = UDR0;
    if ((status & (uint8_t)((1u << FE0) | (1u << DOR0) | (1u << UPE0))) != 0u) {
        return;
    }

    uint8_t next = (uint8_t)((g_uart_rx_head + 1u) & UART_RX_RING_MASK);
    if (next != g_uart_rx_tail) {
        g_uart_rx_buf[g_uart_rx_head] = data;
        g_uart_rx_head = next;
    }
}

void hal_uart_init(void) {
    uint8_t sreg = SREG;
    cli();

    UCSR0A = (uint8_t)(1u << U2X0);
    UBRR0H = (uint8_t)(UART_UBRR_VAL >> 8);
    UBRR0L = (uint8_t)(UART_UBRR_VAL & 0xFFu);

    /* Enable RX, TX, and RX Complete interrupt; 8 data bits, no parity, 1 stop bit */
    UCSR0B = (uint8_t)((1u << RXEN0) | (1u << TXEN0) | (1u << RXCIE0));
    UCSR0C = (uint8_t)((1u << UCSZ01) | (1u << UCSZ00));

    g_uart_rx_head = 0u;
    g_uart_rx_tail = 0u;

    SREG = sreg;
}

uint8_t hal_uart_rx_pop(uint8_t *out_byte) {
    uint8_t has_data = 0u;
    uint8_t sreg = SREG;
    cli();
    if (g_uart_rx_tail != g_uart_rx_head) {
        *out_byte = g_uart_rx_buf[g_uart_rx_tail];
        g_uart_rx_tail = (uint8_t)((g_uart_rx_tail + 1u) & UART_RX_RING_MASK);
        has_data = 1u;
    }
    SREG = sreg;
    return has_data;
}

void hal_uart_tx_byte(uint8_t b) {
    while ((UCSR0A & (uint8_t)(1u << UDRE0)) == 0u) {
        /* wait for transmit data register empty */
    }
    UDR0 = b;
}

void hal_uart_tx_str(const char *s) {
    while (*s != '\0') {
        hal_uart_tx_byte((uint8_t)(*s));
        s++;
    }
}

#endif /* __AVR__ */
