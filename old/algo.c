#include "../algo.h"

#include <stdlib.h>

typedef enum {
    ST_SETTLING,        // wait in the current cell until stress has converged
    ST_PROBING,         // try a neighbouring cell and watch the response
    ST_PANIC_RECOVERY,  // stress shot up: get the baby out of panic
    ST_DONE             // at (F1, A1) and calm
} AlgoState;

// Stress model (%)
#define STRESS_MIN      10.0f   // lowest stress in the model (%)
#define STRESS_MAX     100.0f   // highest stress in the model (%)
#define STRESS_CRY_SAT  50.0f   // stress at which crying saturates, Figure 2 (%)

// Heart-rate mapping, Figure 1
#define HR_BPM_AT_MIN   60.0f   // heart rate at STRESS_MIN (bpm)
#define HR_BPM_PER_PCT   2.0f   // heart-rate rise per % stress (bpm/%)
#define HR_DELAY_EST     3.0f   // ASSUMED: heart-rate lag (s), the algorithm's own copy

// Crying mapping, Figure 2
#define CRY_MAX      100.0f     // top of the crying scale (%)
#define CRY_FLOOR    5.0f       // ASSUMED: crying at STRESS_MIN (%)
#define CRY_SAT_ON  98.0f       // ASSUMED: switch to heart rate at/above this (%)
#define CRY_SAT_OFF 94.0f       // ASSUMED: switch back to crying below this (%)

// Grid
#define CELL_MIN 1              // lowest F / A index
#define CELL_MAX 5              // highest F / A index
#define START_F  5              // baby always starts at K9 = (F5, A5)
#define START_A  5
#define GOAL_F   1              //target (F1, A1)
#define GOAL_A   1

#define WIN_N           40      // ASSUMED: window W = WIN_N * DT = 4 (s) at DT = 0.1 (s)

static AlgoState state;
static Command   cmd;
static StressSrc src_mode;      //which sensor the estimate currently uses
static float     t_entered_s;                 // replaces t_entered: when the current cell was entered (s)
static float     win_t[WIN_N], win_s[WIN_N];  // ring buffer of (t, s) samples
static int       win_head, win_count;
static StressSrc win_src;                     // source the buffered samples came from
static float     s_settled;                   // window mean at the last convergence (%)
static int   input_valid(Measurement m);                        // plausibility, not the model range
static void  window_update(float t_s, float s, StressSrc src);  // clear on src change; skip samples inside the sensor delay
static float window_slope(void);                                // least-squares slope over the buffer (%/s)
static float window_mean(void);                                 // (%)
static void window_clear(void);
static int   panic_detected(float s, float t_s);
static int   move_to(int f, int a, float t_s);  // exactly one orthogonal step inside the grid, else return 0;
// sets cmd, resets t_entered_s, clears the window

void algo_init(void)
{
    state       = ST_SETTLING;
    cmd.f       = START_F;
    cmd.a       = START_A;
    t_entered_s = 0.0f;
    src_mode    = SRC_CRY;      // switches to SRC_HR on the first sample, since the baby starts crying at 100 (%)
    win_src     = SRC_CRY;
    window_clear();
    s_settled   = STRESS_MAX;   // so a relative panic check can't fire before the first settle
}

float algo_estimate_stress(Measurement m, StressSrc *src)
{
    /* Crying responds instantly below 50% stress (Figure 2), so it is used until it
       saturates; above that, heart rate is the only usable estimate.
       Hysteresis on the switch prevents flip-flopping on noise. Justified in Section 3.3. */
    float s_hr  = STRESS_MIN + (m.bpm - HR_BPM_AT_MIN) / HR_BPM_PER_PCT;
    float s_cry = STRESS_MIN + (STRESS_CRY_SAT - STRESS_MIN) * (m.cry_pct - CRY_FLOOR) / (CRY_MAX - CRY_FLOOR);

    if (s_hr  < STRESS_MIN)     s_hr  = STRESS_MIN;
    if (s_hr  > STRESS_MAX)     s_hr  = STRESS_MAX;
    if (s_cry < STRESS_MIN)     s_cry = STRESS_MIN;
    if (s_cry > STRESS_CRY_SAT) s_cry = STRESS_CRY_SAT;

    if (src_mode == SRC_CRY && m.cry_pct >= CRY_SAT_ON) {
        src_mode = SRC_HR;
    } else if (src_mode == SRC_HR && m.cry_pct < CRY_SAT_OFF) {
        src_mode = SRC_CRY;
    }
    // between CRY_SAT_OFF and CRY_SAT_ON: keep the current mode

    *src = src_mode;
    if (src_mode == SRC_CRY) return s_cry;
    return (s_hr > s_cry) ? s_hr : s_cry;   // crying is the floor in heart-rate mode
}

Command algo_step(Measurement m, float t_s)
{
    if (!input_valid(m)) return cmd;          // garbage or missing sample: hold the cell, decide nothing

    StressSrc src;
    float s = algo_estimate_stress(m, &src);
    window_update(t_s, s, src);

    if (state != ST_PANIC_RECOVERY && panic_detected(s, t_s))
        state = ST_PANIC_RECOVERY;            // checked every step, from every state

    switch (state) {
        case ST_SETTLING:        // full, flat window (or timeout) -> s_settled = mean -> ST_PROBING, or ST_DONE at goal
            break;
        case ST_PROBING:         // drop -> keep, ST_SETTLING | rise -> back | flat until T_JUDGE -> back
            break;
        case ST_PANIC_RECOVERY:  // back up the path stack until stress comes down
            break;
        case ST_DONE:            // stress above CALM_EXIT -> ST_SETTLING
            break;
    }

    return cmd;
}

static int  input_valid(Measurement m)               { (void)m; return 1; }
static void window_clear(void)                       { win_head = 0; win_count = 0; }
static void window_update(float t_s, float s, StressSrc src) { (void)t_s; (void)s; (void)src; }
static float window_slope(void)                      { return 0.0f; }
static float window_mean(void)                       { return 0.0f; }
static int  panic_detected(float s, float t_s)       { (void)s; (void)t_s; return 0; }

static int move_to(int f, int a, float t_s)
{
    if (f < CELL_MIN || f > CELL_MAX || a < CELL_MIN || a > CELL_MAX) return 0;
    if (abs(f - cmd.f) + abs(a - cmd.a) != 1) return 0;   // exactly one orthogonal step, no diagonals
    cmd.f = f;
    cmd.a = a;
    t_entered_s = t_s;
    window_clear();
    return 1;
}
