#include <stdio.h>
#include "algorithm.h"
#include "fake_baby.h"

int main(void) {
    int f = 5;
    int a = 5;
    float bpm;
    float t;
    algo_init();
    baby_init();
    int last_f = f, last_a = a;
    for (int i = 0; i < 3000; i++) {
        t = i * 0.1f;
        bpm = baby_update(f, a, 0.1f);
        algo_step(bpm, 0.0f, t, &f, &a);
        if (f != last_f || a != last_a) {
            printf("t = %.1f  cell (%d,%d)  s_true = %.2f\n", t, f, a, baby_true_stress());
            last_f = f;
            last_a = a;
        }
    }
}
