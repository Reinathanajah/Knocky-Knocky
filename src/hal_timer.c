#include "hal_timer.h"
#include "board_pins.h"

#ifdef __AVR__

#include <avr/io.h>
#include <avr/interrupt.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

/*
 * Timer1 CTC 1 ms configuration at 16 MHz with prescaler 64 (>> 6):
 *   tick_hz = F_CPU >> 6 = 250,000 Hz
 *   1 ms compare match = (250,000 / 1000) - 1 = 249
 */
#define TIMER1_OCR1A_1MS  ((uint16_t)(((F_CPU >> 6) / 1000UL) - 1UL))

static volatile uint32_t g_millis = 0u;
static volatile uint32_t g_last_knock_ms = 0u;
static volatile uint32_t g_knock_ring[KNOCK_RING_SIZE];
static volatile uint8_t  g_knock_head = 0u;
static volatile uint8_t  g_knock_tail = 0u;

ISR(TIMER1_COMPA_vect) {
    g_millis++;
}

ISR(INT0_vect) {
    const uint32_t now = g_millis;
    if ((uint32_t)(now - g_last_knock_ms) < (uint32_t)KNOCK_DEBOUNCE_MS) {
        return;
    }
    g_last_knock_ms = now;

    const uint8_t next = (uint8_t)((g_knock_head + 1u) & KNOCK_RING_MASK);
    if (next != g_knock_tail) {
        g_knock_ring[g_knock_head] = now;
        g_knock_head = next;
    }
}

void hal_timer_and_knock_init(void) {
    uint8_t sreg = SREG;
    cli();

    /* Configure Timer1 in CTC mode (WGM12 = 1), prescaler 64 (CS11 | CS10) */
    TCCR1A = 0u;
    TCCR1B = 0u;
    TCNT1  = 0u;
    OCR1A  = TIMER1_OCR1A_1MS;
    TCCR1B = (uint8_t)((1u << WGM12) | (1u << CS11) | (1u << CS10));
    TIMSK1 = (uint8_t)(1u << OCIE1A);

    /* Configure PD2 (INT0) as input with internal pull-up, falling-edge trigger */
    DDRD  &= (uint8_t)~(1u << KNOCK_INPUT_BIT);
    PORTD |= (uint8_t)(1u << KNOCK_INPUT_BIT);
    EICRA  = (uint8_t)((EICRA & (uint8_t)~((1u << ISC01) | (1u << ISC00))) | (1u << ISC01));
    EIFR   = (uint8_t)(1u << INTF0);
    EIMSK |= (uint8_t)(1u << INT0);

    SREG = sreg;
}

uint32_t hal_millis(void) {
    uint8_t sreg = SREG;
    cli();
    uint32_t now = g_millis;
    SREG = sreg;
    return now;
}

uint8_t hal_knock_pop(uint32_t *out_timestamp_ms) {
    uint8_t has_item = 0u;
    uint8_t sreg = SREG;
    cli();
    if (g_knock_tail != g_knock_head) {
        *out_timestamp_ms = g_knock_ring[g_knock_tail];
        g_knock_tail = (uint8_t)((g_knock_tail + 1u) & KNOCK_RING_MASK);
        has_item = 1u;
    }
    SREG = sreg;
    return has_item;
}

void hal_knock_flush(void) {
    uint8_t sreg = SREG;
    cli();
    g_knock_tail = g_knock_head;
    SREG = sreg;
}

void hal_actuators_init(void) {
    DDRB  |= ACTUATOR_ALL_MASK;
    PORTB &= (uint8_t)~ACTUATOR_ALL_MASK;
}

void hal_actuators_set(uint8_t mask) {
    PORTB = (uint8_t)((PORTB & (uint8_t)~ACTUATOR_ALL_MASK) | (mask & ACTUATOR_ALL_MASK));
}

void hal_actuators_clear_all(void) {
    PORTB &= (uint8_t)~ACTUATOR_ALL_MASK;
}

#endif /* __AVR__ */
