// gui.c -- display on the PYNQ. Only compiled on the board (needs libpynq).
#include <libpynq.h>
#include <stdio.h>
#include "gui.h"

static display_t disp;
static FontxFile fx[2];
static uint8_t glyph[FontxGlyphBufSize];
static uint8_t fw, fh;   // font width and height in pixels

static void line(int row, const char *txt, uint16_t color) {
    displayDrawString(&disp, fx, 5, (row + 1) * (fh + 8), (uint8_t *)txt, color);
}

void gui_init(void) {
    pynq_init();
    display_init(&disp);
    displayFillScreen(&disp, RGB_BLACK);
    InitFontx(fx, "../../fonts/ILGH16XB.FNT", "");
    GetFontx(fx, 0, glyph, &fw, &fh);
    displaySetFontDirection(&disp, TEXT_DIRECTION0);
}

void gui_update(float t, int f, int a, float bpm, float cry, float stress,
                const char *phase, const char *status) {
    char buf[64];
    displayFillScreen(&disp, RGB_BLACK);
    snprintf(buf, sizeof buf, "Decision Making %4.0f s", t);  line(0, buf, RGB_WHITE);
    snprintf(buf, sizeof buf, "Cell:   F%d  A%d", f, a);      line(2, buf, RGB_YELLOW);
    snprintf(buf, sizeof buf, "Stress: %5.1f %%", stress);    line(3, buf, RGB_WHITE);
    snprintf(buf, sizeof buf, "BPM:    %3.0f", bpm);          line(4, buf, RGB_WHITE);
    snprintf(buf, sizeof buf, "Crying: %3.0f %%", cry);       line(5, buf, RGB_WHITE);
    snprintf(buf, sizeof buf, "Phase:  %s", phase);           line(7, buf, RGB_CYAN);
    line(8, status, RGB_GREEN);
}

void gui_close(void) {
    display_destroy(&disp);
    pynq_destroy();
}