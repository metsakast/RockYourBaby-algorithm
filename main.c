/* main.c - runs the Decision Making submodule on laptop.
 *
 */

#ifndef BOARD
#define _DEFAULT_SOURCE   // makes usleep visible on Linux
#include <stdio.h>
#include "algorithm.h"
#include "fake_baby.h"
#ifdef USE_GUI
#include "gui.h"
#endif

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

    #ifdef USE_GUI
        gui_init();
    #endif

    printf("  t (s)   cell      BPM   stress   decision\n");
    for (int i = 0; i < 3000; i++) {
        t = i * 0.1f;
        bpm = baby_update(f, a, 0.1f);
        algo_step(bpm, baby_cry(), t, &f, &a);
        #ifdef USE_GUI
        if (i % 10 == 0 || algo_done())
            gui_update(t, f, a, bpm, baby_cry(), stress_from_bpm(bpm),
                       algo_phase_name(), algo_status());
        #endif
        if (algo_done()) break;
        #if SPEEDUP > 0
        sleep_ms(100 / SPEEDUP);
        #endif
    }
    printf("Finished at t = %.1f s in cell (%d,%d)\n", t, f, a);
    #ifdef USE_GUI
    sleep_ms(10000);   // keep the final screen visible for 10 s
    gui_close();
    #endif
    return 0;
}
#endif