#ifndef KNOCKY_HAL_TIMER_H
#define KNOCKY_HAL_TIMER_H

#include <stdint.h>

#define KNOCK_RING_SIZE  16u
#define KNOCK_RING_MASK  (KNOCK_RING_SIZE - 1u)

void hal_timer_and_knock_init(void);

uint32_t hal_millis(void);

uint8_t hal_knock_pop(uint32_t *out_timestamp_ms);

void hal_knock_flush(void);

void hal_actuators_init(void);
void hal_actuators_set(uint8_t mask);
void hal_actuators_clear_all(void);

#endif
