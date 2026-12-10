/* Decision Making algorithm.
* Starts in cell (F5,A5) and walks down towards (F1,A1):
 *   SETTLING: wait until the averaged stress stops changing (or SETTLE_MAX)
 *   TESTING : move one step (F-1 or A-1) and wait LAG + JUDGE seconds;
 *             if stress dropped by more than DELTA keep the move, otherwise go back
 *             and try the other direction next time
 *   DONE    : reached (F1,A1) and settled
 * Stress comes from heart rate above 50 %, from crying below.
 */

#include "algorithm.h"
#include <stdio.h>

#define LAG 5.0f          // ASSUMED: s from a move until the heart rate reacts (baby + sensor)
#define JUDGE 6.0f        // ASSUMED: s after LAG to wait for a drop before going back
#define FILTER 2.0f       // ASSUMED: s; the stress is averaged over roughly this long
#define FLAT 0.4f         // ASSUMED: %/s; stress changing slower than this = settled
#define SETTLE_MAX 20.0f  // ASSUMED: s; stop waiting for "settled" after this long
#define CRY_FLOOR 5.0f    // ASSUMED: crying % of a calm baby (10 % stress)
#define DELTA 3.0f        // threshold to confidently discard noise
#define BPM_MIN 60.0f     // lowest bpm bound that is defined
#define STRESS_MIN 10.0f  // when baby gets calm

typedef enum { PH_SETTLING, PH_TESTING, PH_DONE } Phase;    // all phase variants
static int current_cell_f = 5;
static int current_cell_a = 5;
static float t_entered = 0.0f;
static Phase phase;
static float s_before;
static int prev_a, prev_f;   // previous matrix coordinates
static int first_failed;     // index of the next candidate move to try after one has failed
static float s_avg;          // averaged stress (%)
static int use_cry;          // 1: stress comes from crying (below 50 %), 0: from heart rate
static float s_avg_last;     // s_avg one second ago, to see if it still changes
static float t_last;         // when s_avg_last was taken
static const char *last_status = "starting";   // last decision, for the display

static int next_move(float t) {
    //1 if it moved, 0 if there's nothing left to try
    int cand_f[2], cand_a[2];
    int n = 0;
    int f = current_cell_f;
    int a = current_cell_a;

    // chooses whether to move down by amplitude or frequency.
    if (f >= a) {
        if (f - 1 >= 1) { cand_f[n] = f - 1;    cand_a[n] = a; n++;}
        if (a - 1 >= 1) { cand_f[n] = f;        cand_a[n] = a - 1; n++;}
    } else {
        if (a - 1 >= 1) { cand_f[n] = f;        cand_a[n] = a - 1; n++;}
        if (f - 1 >= 1) { cand_f[n] = f - 1;    cand_a[n] = a; n++;}
    }
    if (first_failed >= n) return 0; // nothing left to try: stuck

    prev_f = current_cell_f;
    prev_a = current_cell_a;
    current_cell_a = cand_a[first_failed];
    current_cell_f = cand_f[first_failed];
    t_entered = t;
    return 1;   // moved
}

void algo_init(void) {
    // initializes all the algorithm variables
    current_cell_a = 5;
    current_cell_f = 5;
    t_entered = 0.0f;
    phase = PH_SETTLING;
    first_failed = 0;
    s_before = 0.0f;
    prev_f = 5;
    prev_a = 5;
    s_avg = 100.0f;
    s_avg_last = 100.0f;
    t_last = 0.0f;
    use_cry = 0;
}

static void log_line(float t, int from_f, int from_a, float bpm, float s, const char *what) {
    // logs all of instantaneous data into the console in a table format.
    last_status = what;
    printf("%7.1f   (F%d,A%d)   %3.0f   %5.1f %%  %-17s", t, from_f, from_a, bpm, s, what);
    if (current_cell_f != from_f || current_cell_a != from_a)
        printf(" -> (F%d,A%d)", current_cell_f, current_cell_a);
    printf("\n");
}

int algo_done(void) {
    return phase == PH_DONE;
}

const char *algo_status(void) {
    return last_status;
}

const char *algo_phase_name(void) {
    if (phase == PH_SETTLING) return "SETTLING";
    if (phase == PH_TESTING)  return "TESTING";
    return "DONE";
}

void algo_step(float bpm, float cry_pct, float t, int *f, int *a) {
    //coordinates the next algorithm step. Outputs f and a, meant to be called every 100ms

    //if bpm is within defined bounds and phase isn't DONE
    if (bpm >= 50.0f && bpm <= 250.0f && phase != PH_DONE) {   // 0 or nonsense: hold, decide nothing
        float s_hr = stress_from_bpm(bpm);
        if (s_hr < 45.0f) use_cry = 1;                        // calm enough: crying is not saturated
        if (s_hr > 55.0f) use_cry = 0;                        // crying stuck at 100 %: use heart rate
        float s = s_hr;
        if (use_cry) s = 10.0f + 40.0f * (cry_pct - CRY_FLOOR) / (100.0f - CRY_FLOOR);   // Figure 2
        s_avg += (s - s_avg) * 0.1f / FILTER;                   // average out the noise
        float waited = t - t_entered;
        int from_f = current_cell_f, from_a = current_cell_a;

        if (phase == PH_SETTLING && t - t_last >= 1.0f) {        // once per second
            float change = s_avg - s_avg_last;                   // % in the last second
            s_avg_last = s_avg;
            t_last = t;
            int flat = change < FLAT && change > -FLAT;          //1 if flat, 0 if slope != 0
            //if waited time is longer OR equal to LAG and flat is TRUE ||(or) waited is bigger OR equal to SETTLE_MAX
            if ((waited >= LAG && flat) || waited >= SETTLE_MAX) {
                if (current_cell_f == 1 && current_cell_a == 1) {// set phase DONE if at (A1;F1)
                    log_line(t, from_f, from_a, bpm, s_avg, "calm: DONE");
                    phase = PH_DONE;
                } else {
                    s_before = s_avg;
                    if (!next_move(t)) {                         // both failed: noise, try again
                        first_failed = 0;
                        next_move(t);
                    }
                    // (F1,A1) is always K1: don't test it, just settle there
                    phase = (current_cell_f == 1 && current_cell_a == 1) ? PH_SETTLING : PH_TESTING;
                    log_line(t, from_f, from_a, bpm, s_avg, "settled");
                }
            }
        }
        else if (phase == PH_TESTING && waited >= LAG) {         // ignore the lag after a move
            if (s_avg < s_before - DELTA) {                      // KEEP, then settle again
                first_failed = 0;
                phase = PH_SETTLING;
                t_entered = t;
                log_line(t, from_f, from_a, bpm, s_avg, "dropped, keep");
            }
            else if (waited >= LAG + JUDGE) {                    // no drop in time: BACK
                current_cell_f = prev_f;
                current_cell_a = prev_a;
                t_entered = t;
                first_failed++;
                phase = PH_SETTLING;
                log_line(t, from_f, from_a, bpm, s_avg, "no drop, go back");
            }
        }
    }
    *f = current_cell_f;
    *a = current_cell_a;
}

float stress_from_bpm(float bpm) {
    float s = STRESS_MIN + (bpm - BPM_MIN) / 2.0f;
    if (s < STRESS_MIN) s = STRESS_MIN;
    else if (s > 100.0f) s = 100.0f;
    return s;
}