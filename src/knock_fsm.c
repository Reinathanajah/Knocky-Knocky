#include "knock_fsm.h"
#include "board_pins.h"

/*
 * Two built-in secret knock patterns normalized to fixed-point Q8 (1.0 == 256 == 1 << 8):
 *   Pattern 1 ("Shave and a Haircut", adopted from RTOS SecretKnockPatternFsm):
 *     7 knocks, 6 intervals: {0.50, 0.25, 0.25, 0.50, 1.00, 0.25} << 8
 *   Pattern 2 ("Double-Tap Cadence"):
 *     5 knocks, 4 intervals: {0.50, 0.50, 1.00, 0.50} << 8
 */
static const KnockPatternDef k_patterns[PATTERN_COUNT] = {
    {
        "Shave and a Haircut",
        7u,
        {128u, 64u, 64u, 128u, 256u, 64u, 0u}
    },
    {
        "Double-Tap Cadence",
        5u,
        {128u, 128u, 256u, 128u, 0u, 0u, 0u}
    }
};

/* ---------- Non-Blocking XOR Guard Helpers ---------- */

SerialPatternToken knock_guard_serial_xor(uint8_t rx_byte) {
    /* Ignore CR (0x0D) and LF (0x0A) immediately via XOR zero-compare */
    if (((uint8_t)(rx_byte ^ 0x0Du) == 0u) || ((uint8_t)(rx_byte ^ 0x0Au) == 0u)) {
        return SERIAL_PAT_IGNORE;
    }

    /* Strict constant-time XOR checks against ASCII '1' (0x31) and '2' (0x32) */
    if ((uint8_t)(rx_byte ^ (uint8_t)'1') == 0u) {
        return SERIAL_PAT_1;
    }
    if ((uint8_t)(rx_byte ^ (uint8_t)'2') == 0u) {
        return SERIAL_PAT_2;
    }
    return SERIAL_PAT_INVALID;
}

static void fsm_store_pattern_guarded(KnockFsmContext *ctx, uint8_t pattern_id) {
    ctx->active_pattern = pattern_id;
    ctx->pattern_xor    = (uint8_t)(pattern_id ^ PATTERN_XOR_SALT);
}

static uint8_t fsm_verify_pattern_guard(const KnockFsmContext *ctx) {
    if ((uint8_t)(ctx->active_pattern ^ ctx->pattern_xor) != PATTERN_XOR_SALT) {
        return 0u;
    }
    return ((ctx->active_pattern == 1u) || (ctx->active_pattern == 2u)) ? 1u : 0u;
}

/* ---------- Bitwise Q8 Fixed-Point Pattern Matcher ---------- */

uint8_t knock_match_pattern_q8(uint8_t pattern_id, const uint32_t *timestamps_ms, uint8_t knock_count) {
    if ((pattern_id < 1u) || (pattern_id > PATTERN_COUNT)) {
        return 0u;
    }

    const KnockPatternDef *pat = &k_patterns[pattern_id - 1u];
    if ((knock_count != pat->knock_count) || (knock_count < 2u)) {
        return 0u;
    }

    const uint8_t interval_count = (uint8_t)(knock_count - 1u);
    uint32_t raw_intervals[MAX_INTERVALS];
    uint32_t max_interval = 0u;

    for (uint8_t i = 0u; i < interval_count; i++) {
        uint32_t dt = (uint32_t)(timestamps_ms[i + 1u] - timestamps_ms[i]);
        raw_intervals[i] = dt;
        if (dt > max_interval) {
            max_interval = dt;
        }
    }

    if (max_interval == 0u) {
        return 0u;
    }

    /*
     * Normalize each interval to Q8 using left shift (<< 8) and compare against
     * target ratio with 25% tolerance computed via right shift (>> 2).
     */
    for (uint8_t i = 0u; i < interval_count; i++) {
        uint32_t scaled_q8 = (raw_intervals[i] << Q8_SHIFT) / max_interval;
        uint16_t expected  = pat->q8_intervals[i];
        uint16_t tol       = (uint16_t)(expected >> TOLERANCE_SHIFT);
        uint32_t diff      = (scaled_q8 >= (uint32_t)expected)
                                 ? (scaled_q8 - (uint32_t)expected)
                                 : ((uint32_t)expected - scaled_q8);
        if (diff > (uint32_t)tol) {
            return 0u;
        }
    }

    return 1u;
}

/* ---------- Encapsulated State Subroutines ---------- */

static void fsm_enter_idle(KnockFsmContext *ctx, uint32_t now_ms) {
    ctx->state            = KNOCK_STATE_IDLE;
    ctx->knock_count      = 0u;
    ctx->timed_out_empty  = 0u;
    ctx->state_enter_ms   = now_ms;
    ctx->last_activity_ms = now_ms;
    fsm_store_pattern_guarded(ctx, 0u);

    if (ctx->io.actuators_set != 0) {
        ctx->io.actuators_set(0u);
    }
    if (ctx->io.knock_flush != 0) {
        ctx->io.knock_flush();
    }
    if (ctx->io.lcd_show != 0) {
        ctx->io.lcd_show("Pilih Pola (1/2)", "Input Serial UART");
    }
    if (ctx->io.uart_print != 0) {
        ctx->io.uart_print("[IDLE] Pilih pola ketukan (1 atau 2):\r\n");
    }
}

static void fsm_enter_listening(KnockFsmContext *ctx, uint8_t pattern_id, uint32_t now_ms) {
    ctx->state            = KNOCK_STATE_LISTENING;
    ctx->knock_count      = 0u;
    ctx->timed_out_empty  = 0u;
    ctx->state_enter_ms   = now_ms;
    ctx->last_activity_ms = now_ms;
    fsm_store_pattern_guarded(ctx, pattern_id);

    if (ctx->io.actuators_set != 0) {
        ctx->io.actuators_set(0u);
    }
    if (ctx->io.knock_flush != 0) {
        ctx->io.knock_flush();
    }

    if (pattern_id == 1u) {
        if (ctx->io.lcd_show != 0) {
            ctx->io.lcd_show("Menerima Ketukan 1..", "Ketuk sekarang");
        }
        if (ctx->io.uart_print != 0) {
            ctx->io.uart_print("Menerima Ketukan 1...\r\n");
        }
    } else {
        if (ctx->io.lcd_show != 0) {
            ctx->io.lcd_show("Menerima Ketukan 2..", "Ketuk sekarang");
        }
        if (ctx->io.uart_print != 0) {
            ctx->io.uart_print("Menerima Ketukan 2...\r\n");
        }
    }
}

static void fsm_enter_feedback(KnockFsmContext *ctx,
                               uint8_t actuator_mask,
                               const char *lcd_line0,
                               const char *lcd_line1,
                               const char *uart_msg,
                               uint32_t now_ms) {
    ctx->state          = KNOCK_STATE_FEEDBACK;
    ctx->state_enter_ms = now_ms;

    if (ctx->io.actuators_set != 0) {
        ctx->io.actuators_set(actuator_mask);
    }
    if (ctx->io.lcd_show != 0) {
        ctx->io.lcd_show(lcd_line0, lcd_line1);
    }
    if (ctx->io.uart_print != 0) {
        ctx->io.uart_print(uart_msg);
    }
}

static void fsm_subroutine_verify(KnockFsmContext *ctx, uint32_t now_ms) {
    ctx->state = KNOCK_STATE_VERIFY;

    if (!fsm_verify_pattern_guard(ctx)) {
        fsm_enter_feedback(ctx, LED_RED_MASK, "Salah Ketuk, wlee!!", "Guard Pola Gagal", "Salah Ketuk, wlee!!\r\n", now_ms);
        return;
    }

    if (ctx->timed_out_empty != 0u) {
        fsm_enter_feedback(ctx, LED_RED_MASK, "Waktu habis", "Kembali ke awal", "Waktu habis\r\n", now_ms);
        return;
    }

    uint8_t ok = knock_match_pattern_q8(ctx->active_pattern, ctx->timestamps_ms, ctx->knock_count);
    if (ok != 0u) {
        /* Pattern verified: engage Green LED and Door Lock Actuator simultaneously */
        fsm_enter_feedback(
            ctx,
            (uint8_t)(LED_GREEN_MASK | ACTUATOR_LOCK_MASK),
            "Ketukan",
            "terverifikasi",
            "Ketukan terverifikasi\r\n",
            now_ms
        );
    } else {
        /* Pattern rejected: engage Red LED only */
        fsm_enter_feedback(
            ctx,
            LED_RED_MASK,
            "Salah Ketuk, wlee!!",
            "Akses Ditolak",
            "Salah Ketuk, wlee!!\r\n",
            now_ms
        );
    }
}

/* ---------- Public FSM Event Dispatchers ---------- */

void knock_fsm_init(KnockFsmContext *ctx, KnockIoOps io, uint32_t now_ms) {
    ctx->io = io;
    fsm_enter_idle(ctx, now_ms);
}

void knock_fsm_on_serial_byte(KnockFsmContext *ctx, uint8_t rx_byte, uint32_t now_ms) {
    SerialPatternToken tok = knock_guard_serial_xor(rx_byte);
    if (tok == SERIAL_PAT_IGNORE) {
        return;
    }

    if (ctx->state != KNOCK_STATE_IDLE) {
        return;
    }

    if ((tok == SERIAL_PAT_1) || (tok == SERIAL_PAT_2)) {
        fsm_enter_listening(ctx, (uint8_t)tok, now_ms);
    } else {
        if (ctx->io.uart_print != 0) {
            ctx->io.uart_print("[GUARD] Input tidak valid (hanya 1 atau 2)\r\n");
        }
    }
}

void knock_fsm_on_knock(KnockFsmContext *ctx, uint32_t knock_ms) {
    if (ctx->state != KNOCK_STATE_LISTENING) {
        return;
    }

    if (ctx->knock_count < MAX_KNOCKS) {
        ctx->timestamps_ms[ctx->knock_count] = knock_ms;
        ctx->knock_count++;
        ctx->last_activity_ms = knock_ms;

        /* If maximum expected knocks for selected pattern is reached, verify immediately */
        if (fsm_verify_pattern_guard(ctx) != 0u) {
            uint8_t target = k_patterns[ctx->active_pattern - 1u].knock_count;
            if (ctx->knock_count >= target) {
                ctx->timed_out_empty = 0u;
                fsm_subroutine_verify(ctx, knock_ms);
            }
        }
    }
}

void knock_fsm_tick(KnockFsmContext *ctx, uint32_t now_ms) {
    if (ctx->state == KNOCK_STATE_LISTENING) {
        if ((uint32_t)(now_ms - ctx->last_activity_ms) >= (uint32_t)KNOCK_TIMEOUT_MS) {
            if (ctx->knock_count < 2u) {
                /* Timeout elapsed without a knock sequence */
                ctx->timed_out_empty = 1u;
            } else {
                /* Partial knock sequence timed out -> verify against active pattern */
                ctx->timed_out_empty = 0u;
            }
            fsm_subroutine_verify(ctx, now_ms);
        }
    } else if (ctx->state == KNOCK_STATE_FEEDBACK) {
        if ((uint32_t)(now_ms - ctx->state_enter_ms) >= (uint32_t)FEEDBACK_HOLD_MS) {
            fsm_enter_idle(ctx, now_ms);
        }
    }
}
