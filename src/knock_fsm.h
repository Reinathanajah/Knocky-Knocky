#ifndef KNOCKY_KNOCK_FSM_H
#define KNOCKY_KNOCK_FSM_H

#include <stdint.h>

#define MAX_KNOCKS          8u
#define MAX_INTERVALS       (MAX_KNOCKS - 1u)
#define PATTERN_COUNT       2u

#define Q8_SHIFT            8u
#define Q8_ONE              (1u << Q8_SHIFT)
#define TOLERANCE_SHIFT     2u

#define PATTERN_XOR_SALT    0xA5u

typedef enum {
    SERIAL_PAT_IGNORE  = 0u,
    SERIAL_PAT_1       = 1u,
    SERIAL_PAT_2       = 2u,
    SERIAL_PAT_INVALID = 0xFFu
} SerialPatternToken;

typedef enum {
    KNOCK_STATE_IDLE = 0u,
    KNOCK_STATE_LISTENING,
    KNOCK_STATE_VERIFY,
    KNOCK_STATE_FEEDBACK
} KnockFsmState;

typedef struct {
    void (*lcd_show)(const char *line0, const char *line1);
    void (*uart_print)(const char *msg);
    void (*actuators_set)(uint8_t mask);
    void (*knock_flush)(void);
} KnockIoOps;

typedef struct {
    const char *name;
    uint8_t     knock_count;
    uint16_t    q8_intervals[MAX_INTERVALS];
} KnockPatternDef;

typedef struct {
    KnockFsmState state;
    uint8_t       active_pattern;
    uint8_t       pattern_xor;
    uint8_t       knock_count;
    uint32_t      timestamps_ms[MAX_KNOCKS];
    uint32_t      state_enter_ms;
    uint32_t      last_activity_ms;
    uint8_t       timed_out_empty;
    KnockIoOps    io;
} KnockFsmContext;

SerialPatternToken knock_guard_serial_xor(uint8_t rx_byte);

void knock_fsm_init(KnockFsmContext *ctx, KnockIoOps io, uint32_t now_ms);

void knock_fsm_on_serial_byte(KnockFsmContext *ctx, uint8_t rx_byte, uint32_t now_ms);

void knock_fsm_on_knock(KnockFsmContext *ctx, uint32_t knock_ms);

void knock_fsm_tick(KnockFsmContext *ctx, uint32_t now_ms);

uint8_t knock_match_pattern_q8(uint8_t pattern_id, const uint32_t *timestamps_ms, uint8_t knock_count);

#endif
