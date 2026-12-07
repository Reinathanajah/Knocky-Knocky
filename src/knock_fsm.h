#ifndef KNOCKY_KNOCK_FSM_H
#define KNOCKY_KNOCK_FSM_H

#include <stdint.h>

/* Maximum knocks per secret sequence (intervals = MAX_KNOCKS - 1) */
#define MAX_KNOCKS          8u
#define MAX_INTERVALS       (MAX_KNOCKS - 1u)
#define PATTERN_COUNT       2u

/* Fixed-point Q8 scale (1.0 == 1 << 8 == 256) and 25% tolerance (>> 2) */
#define Q8_SHIFT            8u
#define Q8_ONE              (1u << Q8_SHIFT)
#define TOLERANCE_SHIFT     2u  /* expected >> 2 == 25% tolerance */

/* XOR shadow guard salt protecting active_pattern integrity */
#define PATTERN_XOR_SALT    0xA5u

/* Non-blocking serial pattern selector tokens */
typedef enum {
    SERIAL_PAT_IGNORE  = 0u,
    SERIAL_PAT_1       = 1u,
    SERIAL_PAT_2       = 2u,
    SERIAL_PAT_INVALID = 0xFFu
} SerialPatternToken;

/* Encapsulated FSM states */
typedef enum {
    KNOCK_STATE_IDLE = 0u,
    KNOCK_STATE_LISTENING,
    KNOCK_STATE_VERIFY,
    KNOCK_STATE_FEEDBACK
} KnockFsmState;

/* Hardware callback abstraction so FSM is 100% unit-testable on host and AVR */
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
    uint8_t       active_pattern;   /* 1 or 2 when listening/verifying, 0 in IDLE */
    uint8_t       pattern_xor;      /* active_pattern ^ PATTERN_XOR_SALT          */
    uint8_t       knock_count;
    uint32_t      timestamps_ms[MAX_KNOCKS];
    uint32_t      state_enter_ms;
    uint32_t      last_activity_ms;
    uint8_t       timed_out_empty;  /* 1 if timeout elapsed before sufficient knocks */
    KnockIoOps    io;
} KnockFsmContext;

/* Non-blocking O(1) XOR serial byte guard: accepts strictly '1' or '2' */
SerialPatternToken knock_guard_serial_xor(uint8_t rx_byte);

/* Initialize FSM context and enter IDLE */
void knock_fsm_init(KnockFsmContext *ctx, KnockIoOps io, uint32_t now_ms);

/* Feed one non-blocking UART byte into the FSM */
void knock_fsm_on_serial_byte(KnockFsmContext *ctx, uint8_t rx_byte, uint32_t now_ms);

/* Feed one debounced knock timestamp into the FSM */
void knock_fsm_on_knock(KnockFsmContext *ctx, uint32_t knock_ms);

/* Periodic non-blocking tick handler (checks timeouts and feedback completion) */
void knock_fsm_tick(KnockFsmContext *ctx, uint32_t now_ms);

/* Pure Q8 bitwise interval matcher exposed for direct unit testing */
uint8_t knock_match_pattern_q8(uint8_t pattern_id, const uint32_t *timestamps_ms, uint8_t knock_count);

#endif /* KNOCKY_KNOCK_FSM_H */
