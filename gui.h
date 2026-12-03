#ifndef ROCKYOURBABY_GUI_H
#define ROCKYOURBABY_GUI_H

void gui_init(void);
void gui_update(float t, int f, int a, float bpm, float cry, float stress,
                const char *phase, const char *status);
void gui_close(void);

#endif //ROCKYOURBABY_GUI_H