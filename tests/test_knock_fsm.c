#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../src/board_pins.h"
#include "../src/knock_fsm.h"

static char    g_lcd0[64];
static char    g_lcd1[64];
static char    g_last_uart[128];
static uint8_t g_actuators = 0u;
static int     g_flush_count = 0;

static void mock_lcd(const char *l0, const char *l1) {
    snprintf(g_lcd0, sizeof(g_lcd0), "%s", l0);
    snprintf(g_lcd1, sizeof(g_lcd1), "%s", l1);
}

static void mock_uart(const char *msg) {
    snprintf(g_last_uart, sizeof(g_last_uart), "%s", msg);
}

static void mock_actuators(uint8_t mask) {
    g_actuators = mask;
}

static void mock_flush(void) {
    g_flush_count++;
}

static KnockIoOps mock_io(void) {
    KnockIoOps io = {mock_lcd, mock_uart, mock_actuators, mock_flush};
    return io;
}

static void test_xor_serial_guard(void) {
    assert(knock_guard_serial_xor((uint8_t)'1') == SERIAL_PAT_1);
    assert(knock_guard_serial_xor((uint8_t)'2') == SERIAL_PAT_2);
    assert(knock_guard_serial_xor((uint8_t)'\r') == SERIAL_PAT_IGNORE);
    assert(knock_guard_serial_xor((uint8_t)'\n') == SERIAL_PAT_IGNORE);
    for (uint16_t b = 0u; b < 256u; b++) {
        uint8_t ch = (uint8_t)b;
        if (ch == '1' || ch == '2' || ch == '\r' || ch == '\n') {
            continue;
        }
        assert(knock_guard_serial_xor(ch) == SERIAL_PAT_INVALID);
    }
    printf("[PASS] XOR serial guard accepts strictly '1'/'2' across all 256 byte values\n");
}

static void test_pattern1_tempo_invariant_match(void) {
    KnockFsmContext ctx;
    knock_fsm_init(&ctx, mock_io(), 100u);
    assert(ctx.state == KNOCK_STATE_IDLE);

    /* Reject bad input in IDLE */
    knock_fsm_on_serial_byte(&ctx, (uint8_t)'9', 110u);
    assert(ctx.state == KNOCK_STATE_IDLE);

    /* Select Pattern 1 ('1') */
    knock_fsm_on_serial_byte(&ctx, (uint8_t)'1', 200u);
    assert(ctx.state == KNOCK_STATE_LISTENING);
    assert(strstr(g_last_uart, "Menerima Ketukan 1...") != NULL);

    /* Pattern 1 intervals {0.50, 0.25, 0.25, 0.50, 1.00, 0.25} scaled to slow tempo (base=600ms) */
    const uint32_t knocks[7] = {300u, 600u, 750u, 900u, 1200u, 1800u, 1950u};
    for (uint8_t i = 0u; i < 7u; i++) {
        knock_fsm_on_knock(&ctx, knocks[i]);
    }
    assert(ctx.state == KNOCK_STATE_FEEDBACK);
    assert(strstr(g_last_uart, "Ketukan terverifikasi") != NULL);
    assert(g_actuators == (LED_GREEN_MASK | ACTUATOR_LOCK_MASK));

    /* Auto-return to IDLE after FEEDBACK_HOLD_MS (2048 ms) */
    knock_fsm_tick(&ctx, 1950u + FEEDBACK_HOLD_MS);
    assert(ctx.state == KNOCK_STATE_IDLE);
    assert(g_actuators == 0u);
    printf("[PASS] Pattern 1 verified with Green LED + Lock Actuator and clean IDLE reset\n");
}

static void test_pattern2_match_and_wrong_knock(void) {
    KnockFsmContext ctx;
    knock_fsm_init(&ctx, mock_io(), 0u);

    /* Select Pattern 2 ('2') */
    knock_fsm_on_serial_byte(&ctx, (uint8_t)'2', 50u);
    assert(ctx.state == KNOCK_STATE_LISTENING);
    assert(strstr(g_last_uart, "Menerima Ketukan 2...") != NULL);

    /* Valid Pattern 2 {0.50, 0.50, 1.00, 0.50} with slight human jitter (<25%) */
    const uint32_t good_knocks[5] = {100u, 310u, 500u, 900u, 1110u};
    for (uint8_t i = 0u; i < 5u; i++) {
        knock_fsm_on_knock(&ctx, good_knocks[i]);
    }
    assert(strstr(g_last_uart, "Ketukan terverifikasi") != NULL);
    assert(g_actuators == (LED_GREEN_MASK | ACTUATOR_LOCK_MASK));

    /* Reset to IDLE */
    knock_fsm_tick(&ctx, 1110u + FEEDBACK_HOLD_MS);
    assert(ctx.state == KNOCK_STATE_IDLE);

    /* Wrong Pattern 2 cadence -> Red LED + "Salah Ketuk, wlee!!" */
    knock_fsm_on_serial_byte(&ctx, (uint8_t)'2', 5000u);
    const uint32_t bad_knocks[5] = {5100u, 5200u, 5300u, 5400u, 6400u};
    for (uint8_t i = 0u; i < 5u; i++) {
        knock_fsm_on_knock(&ctx, bad_knocks[i]);
    }
    assert(ctx.state == KNOCK_STATE_FEEDBACK);
    assert(strstr(g_last_uart, "Salah Ketuk, wlee!!") != NULL);
    assert(g_actuators == LED_RED_MASK);
    printf("[PASS] Pattern 2 valid match and wrong-knock Red LED rejection verified\n");
}

static void test_timeout_returns_to_idle(void) {
    KnockFsmContext ctx;
    knock_fsm_init(&ctx, mock_io(), 0u);

    knock_fsm_on_serial_byte(&ctx, (uint8_t)'1', 100u);
    assert(ctx.state == KNOCK_STATE_LISTENING);

    /* Advance past KNOCK_TIMEOUT_MS (2048 ms) with zero knocks */
    knock_fsm_tick(&ctx, 100u + KNOCK_TIMEOUT_MS);
    assert(ctx.state == KNOCK_STATE_FEEDBACK);
    assert(strstr(g_last_uart, "Waktu habis") != NULL);
    assert(g_actuators == LED_RED_MASK);

    /* Advance past FEEDBACK_HOLD_MS -> cleanly back to IDLE */
    knock_fsm_tick(&ctx, 100u + KNOCK_TIMEOUT_MS + FEEDBACK_HOLD_MS);
    assert(ctx.state == KNOCK_STATE_IDLE);
    assert(g_actuators == 0u);
    printf("[PASS] Timeout prints 'Waktu habis' with Red LED and returns cleanly to IDLE\n");
}

int main(void) {
    test_xor_serial_guard();
    test_pattern1_tempo_invariant_match();
    test_pattern2_match_and_wrong_knock();
    test_timeout_returns_to_idle();
    printf("ALL KNOCKY-KNOCKY EMBEDDED C FSM TESTS PASSED.\n");
    return 0;
}
