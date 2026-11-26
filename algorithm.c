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
// new ones - all get reset in algo_init
static Phase phase;
static float s_before;
static int prev_a, prev_f;
static int first_failed;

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

static void log_decision(float t, const char *phase_name, float s, const char *decision) {
    printf("t=%5.1f  (%d,%d)  %-8s  s=%6.2f  s_before=%6.2f  %s\n",
           t, current_cell_f, current_cell_a, phase_name, s, s_before, decision);
}

void algo_step(float bpm, float cry_pct, float t, int *f, int *a) {
    (void)cry_pct;

    if (phase != PH_DONE && t - t_entered >= T_WAIT) {
        float s = stress_from_bpm(bpm);

        if (phase == PH_SETTLING) {
            s_before = s;
            log_decision(t, "SETTLING", s, "RECORD");
            if (next_move(t)) {
                phase = PH_TESTING;
            }
            else {
                phase = PH_DONE;
                log_decision(t, "SETTLING", s, "STUCK");
            }
        }

        else if (phase == PH_TESTING) {  //testing KEEP case
            if (s < s_before - DELTA) {
                first_failed = 0;
                if (current_cell_a == 1 && current_cell_f == 1) {
                    log_decision(t, "TESTING", s, "KEEP -> DONE");
                    phase = PH_DONE;
                } else {
                    log_decision(t, "TESTING", s, "KEEP");
                    s_before = s;
                    if (next_move(t) == 0) {
                        log_decision(t, "TESTING", s, "STUCK");
                        phase = PH_DONE;
                    }
                }
            }
            else {
                if (s <= s_before + DELTA) log_decision(t, "TESTING", s, "BACK FLAT");
                else log_decision(t, "TESTING", s, "BACK RISE");
                current_cell_f = prev_f;
                current_cell_a = prev_a;
                t_entered = t;
                first_failed++;
                phase = PH_SETTLING;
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