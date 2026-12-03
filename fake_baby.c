#include "fake_baby.h"

#include <stdio.h>

#define TIME_CONSTANT 4.0f

static float s_true;
static const int K[6][6] = {   // K[f][a]; each line is one F column of Figure 4, read A1..A5; index 0 unused
    {0, 0, 0, 0, 0, 0},
    {0, 1, 5, 6, 9, 9},        // F1: A1..A5
    {0, 2, 4 ,5, 8, 9},        // F2
    {0, 3, 4, 5, 7, 8},        // F3
    {0, 7, 6, 6, 7, 9},        // F4
    {0, 9, 9, 9, 8, 9},        // F5
};

void baby_init(void) {
    s_true = 100.0f;
}

float baby_update(int f, int a, float dt) {
    float S_opt = 10 + 11.25 * (K[f][a] - 1);
    s_true = s_true + (S_opt - s_true)*dt/TIME_CONSTANT;
    return 60 + 2 * (s_true - 10);
}

float baby_true_stress(void) { return s_true; }   // in fake_baby.c, declared in fake_baby.h

float baby_cry(void) {   // crying level for the display only (Figure 2 shape, CRY_FLOOR 5 % ASSUMED)
    if (s_true >= 50.0f) return 100.0f;
    return 5.0f + 95.0f * (s_true - 10.0f) / 40.0f;
}