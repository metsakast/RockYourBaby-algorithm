#include <stdio.h>
#include "algorithm.h"
#include "fake_baby.h"

#ifdef _WIN32
#include <windows.h>
static void sleep_ms(int ms) { Sleep(ms); }
#else
#include <unistd.h>
static void sleep_ms(int ms) { usleep(ms * 1000); }
#endif

#define SPEEDUP 1   // 1 = real time, 5 = five times faster, 0 = no waiting (tests)


int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);   // print every line immediately, no buffering

    int f = 5;
    int a = 5;
    float bpm;
    float t;
    algo_init();
    baby_init();
    printf("  t (s)   cell      BPM   stress   decision\n");
    for (int i = 0; i < 3000; i++) {
        t = i * 0.1f;
        bpm = baby_update(f, a, 0.1f);
        algo_step(bpm, 0.0f, t, &f, &a);
        if (algo_done()) break;
        if (SPEEDUP > 0) sleep_ms(100 / SPEEDUP);
    }
    printf("Finished at t = %.1f s in cell (%d,%d)\n", t, f, a);
}
