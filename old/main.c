/* main.c - laptop test harness.
 *
 *   ./ryb             run YOUR algorithm against the simulated baby
 *   ./ryb path 5      open-loop baseline: follow the KNOWN example path, waiting 5 s per cell
 *                     (cheating on purpose, to explore timing before you write the algorithm)
 *
 * Output: CSV on stdout (t, f, a, true_stress, bpm, cry). Summary on stderr.
 * Plot it:  ./ryb path 5 > run.csv   then open run.csv in Excel/Python.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "baby_sim.h"
#include "algo.h"

/* Figure 4 of the main document, rows A1..A5, columns F1..F5. */
static const int EXAMPLE[GRID][GRID] = {
    {1, 2, 3, 7, 9},
    {5, 4, 4, 6, 9},
    {6, 5, 5, 6, 9},
    {9, 8, 7, 7, 9},
    {9, 9, 8, 8, 9},
};

/* The known solution path for EXAMPLE, as (f, a). Only used by the baseline mode. */
static const int PATH[][2] = {
    {5,5},{4,5},{4,4},{4,3},{3,3},{3,2},{3,1},{2,1},{1,1}
};
#define PATH_LEN (int)(sizeof PATH / sizeof PATH[0])

#define T_MAX 600.0f   /* give up after 10 simulated minutes */

int main(int argc, char **argv)
{
    int   baseline = (argc >= 3 && strcmp(argv[1], "path") == 0);
    float wait_s   = baseline ? (float)atof(argv[2]) : 0.0f;

    BabySim baby;
    sim_init(&baby, EXAMPLE);
    algo_init();

    int path_i = 0, panics = 0, was_panicked = 0;
    printf("t,f,a,true_stress,bpm,cry\n");

    for (int tick = 0; tick * SIM_DT < T_MAX; tick++) {
        float t = tick * SIM_DT;
        Measurement m = { sim_bpm(&baby), sim_cry(&baby) };
        Command c;

        if (baseline) {
            path_i = (int)(t / wait_s);
            if (path_i >= PATH_LEN) path_i = PATH_LEN - 1;
            c.f = PATH[path_i][0];
            c.a = PATH[path_i][1];
        } else {
            c = algo_step(m, t);
        }

        if (c.f < 1 || c.f > 5 || c.a < 1 || c.a > 5) {
            fprintf(stderr, "t=%.1f: invalid command F%d A%d\n", t, c.f, c.a);
            return 1;
        }

        sim_step(&baby, c.f, c.a);

        if (baby.panicked && !was_panicked) {
            panics++;
            fprintf(stderr, "t=%6.1f s: PANIC at F%d A%d\n", t, c.f, c.a);
        }
        was_panicked = baby.panicked;

        if (tick % 10 == 0)
            printf("%.1f,%d,%d,%.2f,%.1f,%.1f\n", t, c.f, c.a, baby.stress, m.bpm, m.cry_pct);

        if (c.f == 1 && c.a == 1 && baby.stress < sim_sopt(1) + 1.0f) {
            fprintf(stderr, "Calm at t=%.1f s, panics: %d\n", t, panics);
            return 0;
        }
    }
    fprintf(stderr, "NOT calm after %.0f s, panics: %d, final stress %.1f%%\n",
            T_MAX, panics, baby.stress);
    return 0;
}
