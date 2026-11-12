/* baby_sim.h - software model of the RYB baby, for testing the algorithm on a laptop.
 *
 * This is TEST TOOLING, not your submodule. Every constant marked ASSUMED is a guess
 * that must be replaced by values measured on the digital twin.
 */
#ifndef BABY_SIM_H
#define BABY_SIM_H

#define GRID      5
#define SIM_DT    0.1f                          /* simulation tick, seconds */
#define HR_DELAY_TICKS 30                       /* ASSUMED: heart-rate lag = 30 ticks = 3 s */
#define HR_BUF    (HR_DELAY_TICKS + 1)

typedef struct {
    int   k[GRID][GRID];   /* k[a-1][f-1] = K number 1..9, rows = amplitude, cols = frequency */
    float stress;          /* TRUE stress in %, the algorithm must never read this */
    int   panicked;
    float hist[HR_BUF];    /* stress history, used to delay the heart rate */
    int   hist_idx;
} BabySim;

void  sim_init(BabySim *s, const int k[GRID][GRID]);
void  sim_step(BabySim *s, int f, int a);   /* f, a in 1..5 */
float sim_bpm(const BabySim *s);            /* delayed, per Figure 1 */
float sim_cry(const BabySim *s);            /* instant, per Figure 2, in % */
float sim_sopt(int k);

#endif
