//
// Created by patri on 12/11/2026.
//

#ifndef ROCKYOURBABY_ALGORITHM_H
#define ROCKYOURBABY_ALGORITHM_H

void algo_init(void);
void algo_step(float bpm, float cry_pct, float t, int *f, int *a);
float stress_from_bpm(float bpm);
int algo_done(void);

#endif //ROCKYOURBABY_ALGORITHM_H
