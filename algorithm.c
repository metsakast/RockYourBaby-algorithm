#include "algorithm.h"
#include <stdio.h>

#define T_WAIT 6.0f
#define DELTA 3.0f
#define BPM_MIN 60.0f
#define STRESS_MIN 10.0f

typedef enum { PH_SETTLING, PH_TESTING, PH_DONE } Phase;
static int current_cell_f = 5;
static int current_cell_a = 5;
static float t_entered = 0.0f;
static Phase phase;
static float s_before;
static int prev_a, prev_f;
static int first_failed;
static const char *last_status = "starting";   // last decision, for the display

static int next_move(float t) {
    int cand_f[2], cand_a[2];
    int n = 0;
    int f = current_cell_f;
    int a = current_cell_a;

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
    current_cell_a = 5;
    current_cell_f = 5;
    t_entered = 0.0f;
    phase = PH_SETTLING;
    first_failed = 0;
    s_before = 0.0f;
    prev_f = 5;
    prev_a = 5;
}

static void log_line(float t, int from_f, int from_a, float bpm, float s, const char *what) {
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
    (void)cry_pct;

    if (phase != PH_DONE && t - t_entered >= T_WAIT) {
        float s = stress_from_bpm(bpm);
        int from_f = current_cell_f, from_a = current_cell_a;

        if (phase == PH_SETTLING) {
            s_before = s;
            if (next_move(t)) {
                log_line(t, from_f, from_a, bpm, s, "settled");
                phase = PH_TESTING;
            } else {
                log_line(t, from_f, from_a, bpm, s, "STUCK");
                phase = PH_DONE;
            }
        }
        else if (phase == PH_TESTING) {
            if (s < s_before - DELTA) {                      // KEEP
                first_failed = 0;
                if (current_cell_f == 1 && current_cell_a == 1) {
                    log_line(t, from_f, from_a, bpm, s, "calm: DONE");
                    phase = PH_DONE;
                } else {
                    s_before = s;
                    if (next_move(t)) {
                        log_line(t, from_f, from_a, bpm, s, "dropped, keep");
                    } else {
                        log_line(t, from_f, from_a, bpm, s, "dropped, STUCK");
                        phase = PH_DONE;
                    }
                }
            }
            else {                                           // BACK
                const char *what;
                if (s <= s_before + DELTA) {
                    what = "no drop, go back";
                } else {
                    what = "rose, go back";
                }
                current_cell_f = prev_f;
                current_cell_a = prev_a;
                t_entered = t;
                first_failed++;
                phase = PH_SETTLING;
                log_line(t, from_f, from_a, bpm, s, what);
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