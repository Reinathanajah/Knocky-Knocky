#ifndef KNOCKY_HAL_TIMER_H
#define KNOCKY_HAL_TIMER_H

#include <stdint.h>

/* Power-of-two knock event FIFO depth so index wrap uses bitwise AND */
#define KNOCK_RING_SIZE  16u
#define KNOCK_RING_MASK  (KNOCK_RING_SIZE - 1u)

/* Configures Timer1 CTC 1 ms tick and INT0 falling-edge knock interrupt */
void hal_timer_and_knock_init(void);

/* Atomic 32-bit monotonic millisecond tick counter */
uint32_t hal_millis(void);

/* Non-blocking pop of next debounced knock timestamp (returns 1 if available) */
uint8_t hal_knock_pop(uint32_t *out_timestamp_ms);

/* Flushes pending debounced knock timestamps from ring buffer */
void hal_knock_flush(void);

/* Bare-metal actuator register controls (Green LED, Red LED, Door Lock) */
void hal_actuators_init(void);
void hal_actuators_set(uint8_t mask);
void hal_actuators_clear_all(void);

#endif /* KNOCKY_HAL_TIMER_H */
