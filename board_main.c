/* board_main.c - runs the Decision Making submodule on the PYNQ board.
 *
 * Every 100 ms:
 *   1. read every byte that has arrived from the heartbeat board (UART0) and crying board (UART1)
 *   2. heart rate older than 2.5 s counts as 0 (no valid heartbeat)
 *   3. algo_step() decides the cell
 *   4. send the cell to the motor board (UART0 TX) when it changes, and every 1 s as keep-alive
 *
 * Only compiled for the board (make adds -DBOARD); on the laptop main.c + fake_baby.c are used.
 *
 * ASSUMED until agreed with the team (change only the defines / the two parse lines):
 *   heartbeat -> us : ASCII number + newline, e.g. "123\n"   ("0\n" = no valid heartbeat)
 *   crying    -> us : ASCII number + newline, e.g. "57\n"
 *   us -> motors    : "F,A\n", e.g. "3,2\n"
 */
#ifdef BOARD
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 199309L   // makes clock_gettime visible (unless the Makefile already did)
#endif
#include <stdio.h>
#include <time.h>
#include <libpynq.h>
#include "algorithm.h"
#ifdef USE_GUI
#include "gui.h"
#endif

#define PIN_HEART_RX  IO_AR0      // ASSUMED: wire from the heartbeat board's TX
#define PIN_MOTOR_TX  IO_AR1      // ASSUMED: wire to the motor board's RX
#define PIN_CRY_RX    IO_AR2      // ASSUMED: wire from the crying board's TX
#define TICK_MS       100         // algorithm step time (ms)
#define HR_TIMEOUT_S  2.5f        // no heart rate for this long -> send 0 to the algorithm
#define KEEPALIVE_S   1.0f        // resend the cell at least this often (s)

typedef struct {                  // collects the digits of one line from a UART
    int value;                    // number read so far
    int digits;                   // how many digits so far
} LineReader;

static double t0;                 // clock at start-up

static double clock_s(void) {     // Linux clock in s; double because it counts from boot
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static float now_s(void) {        // seconds since start-up
    return (float)(clock_s() - t0);
}

/* Read all bytes that have arrived on this UART, never waiting.
   Returns 1 and puts the number in *out when a complete line was received. */
static int read_number(int uart, LineReader *r, int *out) {
    int got = 0;
    while (uart_has_data(uart)) {                 // uart_recv() waits, so only call it when data is there
        char c = (char)uart_recv(uart);
        if (c >= '0' && c <= '9') {
            if (r->digits < 3) r->value = r->value * 10 + (c - '0');
            r->digits++;
        } else if (c == '\n') {
            if (r->digits >= 1 && r->digits <= 3) { *out = r->value; got = 1; }
            r->value = 0;                         // start the next line
            r->digits = 0;
        } else if (c != '\r') {                   // anything else: garbage, throw the line away
            r->value = 0;
            r->digits = 100;                      // marks the line as bad until the next '\n'
        }
    }
    return got;
}

static void send_cell(int f, int a) {             // "F,A\n" to the motor board
    if (f < 1) f = 1;                             // never send anything outside 1..5
    if (f > 5) f = 5;
    if (a < 1) a = 1;
    if (a > 5) a = 5;
    char msg[5] = { (char)('0' + f), ',', (char)('0' + a), '\n', 0 };
    for (int i = 0; msg[i] != 0; i++) uart_send(UART0, (uint8_t)msg[i]);
}

int main(void) {
#ifdef USE_GUI
    gui_init();                                   // gui_init() also calls pynq_init()
#else
    pynq_init();
#endif
    switchbox_set_pin(PIN_HEART_RX, SWB_UART0_RX);
    switchbox_set_pin(PIN_MOTOR_TX, SWB_UART0_TX);
    switchbox_set_pin(PIN_CRY_RX, SWB_UART1_RX);
    uart_init(UART0);
    uart_init(UART1);
    uart_reset_fifos(UART0);                      // forget bytes from before we started
    uart_reset_fifos(UART1);

    LineReader heart = {0, 0}, cry = {0, 0};
    int last_bpm = 0, last_cry = 100, value;
    int f = 5, a = 5, sent_f = 0, sent_a = 0;
    float t_bpm = -100.0f, t_sent = -100.0f;
#ifdef USE_GUI
    float t_gui = -100.0f;
#endif
    t0 = clock_s();                               // from now on now_s() counts from 0

    algo_init();
    printf("Decision Making running\n");
    while (1) {
        float t = now_s();

        if (read_number(UART0, &heart, &value)) { last_bpm = value; t_bpm = t; }
        if (read_number(UART1, &cry, &value) && value <= 100) last_cry = value;
        int bpm = (t - t_bpm > HR_TIMEOUT_S) ? 0 : last_bpm;   // too old = no heartbeat

        algo_step((float)bpm, (float)last_cry, t, &f, &a);

        if (f != sent_f || a != sent_a || t - t_sent >= KEEPALIVE_S) {
            send_cell(f, a);
            sent_f = f;
            sent_a = a;
            t_sent = t;
        }
#ifdef USE_GUI
        if (t - t_gui >= 1.0f) {
            gui_update(t, f, a, (float)bpm, (float)last_cry, stress_from_bpm((float)bpm),
                       algo_phase_name(), algo_status());
            t_gui = t;
        }
#endif
        int used_ms = (int)((now_s() - t) * 1000.0f);         // keep a steady 100 ms tick
        if (used_ms < TICK_MS) sleep_msec(TICK_MS - used_ms);
    }
    return 0;
}
#endif