#include <stdio.h>
#include "algorithm.h"

int main(void) {
    algo_init();
    /*for (int i = 0; i < 600; i++ ) {
        float t = i * 0.1f;
        int f;
        int a;
        algo_step(0.0f, 0.0f, t, &f, &a);
    }*/
    printf("%.1f", stress_from_bpm(10.0f));
}
