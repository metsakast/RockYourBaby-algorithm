/* baby_sim.c - see baby_sim.h. All ASSUMED constants must be calibrated on the twin. */
#include "../baby_sim.h"

#define S_PANIC       100.0f  /* ASSUMED */
#define TAU           4.0f    /* ASSUMED: time constant of convergence to Sopt, seconds */
#define BLOCK_MARGIN  15.0f   /* ASSUMED: stress this far ABOVE Sopt -> panic block (too soft) */
#define JUMP_MARGIN   15.0f   /* ASSUMED: stress this far BELOW Sopt -> panic jump (too wild) */
#define CRY_FLOOR     5.0f    /* ASSUMED: crying % below 10% stress (Figure 2 shows a small floor) */
#include <math.h>
#include <stdlib.h>

#define BPM_NOISE_SD 2.0f   // ASSUMED (bpm); replace with the measured value from the baby room
#define CRY_NOISE_SD 1.0f   // ASSUMED (%)

static float gauss(void)    // one random number from a standard normal distribution
{
    float u1 = (rand() + 1.0f) / ((float)RAND_MAX + 2.0f);
    float u2 = (rand() + 1.0f) / ((float)RAND_MAX + 2.0f);
    return sqrtf(-2.0f * logf(u1)) * cosf(6.2831853f * u2);
}
/* ASSUMED: K1 = 10%, K8 = 90%, evenly spaced; K9 = panic level. The document gives no numbers. */
float sim_sopt(int k)
{
    if (k >= 9) return S_PANIC;
    return 10.0f + (k - 1) * (80.0f / 7.0f);
}

void sim_init(BabySim *s, const int k[GRID][GRID])
{
    for (int a = 0; a < GRID; a++)
        for (int f = 0; f < GRID; f++)
            s->k[a][f] = k[a][f];
    s->stress   = S_PANIC;               /* the baby starts fully distressed at K9 */
    s->panicked = 0;
    for (int i = 0; i < HR_BUF; i++) s->hist[i] = s->stress;
    s->hist_idx = 0;
}


void sim_step(BabySim *s, int f, int a)
{
    float sopt = sim_sopt(s->k[a - 1][f - 1]);

    if (s->panicked) {
        /* ASSUMED recovery rule: panic ends once you are in a cell whose Sopt matches the
           panic level, i.e. you have gone back to a K9 cell. The document does not say. */
        if (s->stress - sopt <= BLOCK_MARGIN) s->panicked = 0;
    } else if (s->stress < sopt - JUMP_MARGIN) {
        s->stress = S_PANIC;             /* panic jump: immediate */
        s->panicked = 1;
    } else if (s->stress > sopt + BLOCK_MARGIN) {
        s->panicked = 1;                 /* panic block: converges up to S_PANIC */
    }

    float target = s->panicked ? S_PANIC : sopt;
    s->stress += (target - s->stress) * (SIM_DT / TAU);

    s->hist[s->hist_idx] = s->stress;
    s->hist_idx = (s->hist_idx + 1) % HR_BUF;
}

float sim_bpm(const BabySim *s)
{
    float S = s->hist[s->hist_idx];      /* oldest sample = stress HR_DELAY_TICKS ticks ago */
    if (S <= 10.0f) return 60.0f;
    return 60.0f + 2.0f * (S - 10.0f);   /* Figure 1: 60 BPM at 10%, 240 BPM at 100% */
}

float sim_cry(const BabySim *s)
{
    float S = s->stress;
    if (S >= 50.0f) return 100.0f;       /* Figure 2: saturated above 50% */
    if (S <= 10.0f) return CRY_FLOOR;
    return CRY_FLOOR + (S - 10.0f) * (100.0f - CRY_FLOOR) / 40.0f;
}
