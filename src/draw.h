#ifndef DC_BBS_DRAW_H
#define DC_BBS_DRAW_H

#include "term.h"

#include <stdint.h>

#define DRAW_W 640
#define DRAW_H 480
#define DRAW_TERM_Y 40

void draw_set_scheme(int scheme);
void draw_clear(void);
void draw_text(int x, int y, const char *text, int fg, int bg);
void draw_text_scale(int x, int y, const char *text, int fg, int bg, int scale);
int draw_text_width(const char *text, int scale);
void draw_terminal(const term_cell_t cells[TERM_ROWS][TERM_COLS],
                   int cursor_row, int cursor_col, int cursor_on, int blink_on);
void draw_fill(int x, int y, int w, int h, int fg);
void draw_present(void);

#endif
