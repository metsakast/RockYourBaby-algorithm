#include "algorithm.h"
#include <stdio.h>

static int currentCellF = 5;
static int currentCellA = 5;
static float t_entered = 0.0f;

void algo_init(void) {
    currentCellA = 5;
    currentCellF = 5;
    t_entered = 0.0f;
}

void algo_step(float bpm, float cry_pct, float t, int *f, int *a) {

    if (t - t_entered >= 6.0f) {
        if (currentCellF >= currentCellA && currentCellF != 1) {
            currentCellF -= 1;
            t_entered = t;
            printf("CELL F CHANGED, NOW: %d, TIME: %.1f\n", currentCellF, t_entered);
        }
        else if (currentCellA >= currentCellF && currentCellA != 1){
            currentCellA -= 1;
            t_entered = t;
            printf("CELL A CHANGED, NOW: %d, TIME: %.1f\n", currentCellA, t_entered);
        }
    }
    *f = currentCellF;
    *a = currentCellA;
}



