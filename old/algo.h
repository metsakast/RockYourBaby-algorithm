/* algo.h - the Decision Making submodule. Pure C, no hardware calls, so the same file
* compiles on your laptop (with the simulator) and on the PYNQ (with real inputs).
 */
#ifndef ALGO_H
#define ALGO_H

typedef struct {
    float bpm;       /* from the Heartbeat submodule */
    float cry_pct;   /* from the Crying submodule, 0..100 */
} Measurement;

typedef struct {
    int f;           /* frequency region 1..5 */
    int a;           /* amplitude region 1..5 */
} Command;

typedef enum {
    SRC_HR,          /* estimate comes from heart rate (crying saturated) */
    SRC_CRY          /* estimate comes from crying */
} StressSrc;

void    algo_init(void);
Command algo_step(Measurement m, float t_s);   /* call every tick; t_s = time in seconds */
float   algo_estimate_stress(Measurement m, StressSrc *src);

#endif