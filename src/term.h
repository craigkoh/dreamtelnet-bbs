#ifndef DC_BBS_TERM_H
#define DC_BBS_TERM_H

#include <stddef.h>
#include <stdint.h>

#define TERM_COLS 80
#define TERM_ROWS 25
#define TERM_HIST 200

/* One character cell. fg is the 16-color index (bold already folded in).
   bg is 0..7. attr bit 0 is blink. */
typedef struct term_cell {
    uint8_t ch;
    uint8_t fg;
    uint8_t bg;
    uint8_t attr;
} term_cell_t;

#define TERM_BLINK 1

typedef struct term {
    term_cell_t cell[TERM_ROWS][TERM_COLS];
    term_cell_t hist[TERM_HIST][TERM_COLS];
    int hist_count;
    int hist_next;
    int row;
    int col;
    int saved_row;
    int saved_col;
    int base_fg;
    int bold;
    int bg;
    int blink;
    int autowrap;
    int wrap_pending;
    int view_offset;
    int state;
    int csi_priv;
    int csi_param[8];
    int csi_n;
    int csi_current;
    int csi_in_num;
    int emsi_i;
    uint8_t tx[48];
    int tx_len;
    int dirty;
    int blink_used;
    int cursor_row;
    int cursor_col;
    int utf_len;
    int utf_need;
    uint8_t utf_buf[4];
} term_t;

void term_init(term_t *term);
void term_feed(term_t *term, const uint8_t *data, size_t length);
/* A trailing '*' is held in case it is the start of **EMSI_IRQ8E08, and a
   UTF-8 lead is held until its continuation bytes arrive. Release both
   once the board has gone quiet. */
void term_release_hold(term_t *term);
int term_take_tx(term_t *term, uint8_t *dest, size_t capacity);
void term_scroll_view(term_t *term, int delta);
void term_view_live(term_t *term);
/* Copy the 25 rows the user should see. Returns nonzero while scrollback
   is hiding the live screen. */
int term_visible(const term_t *term, term_cell_t out[TERM_ROWS][TERM_COLS]);
int term_live_contains(const term_t *term, const char *needle);
void term_row_text(const term_t *term, int row, char out[TERM_COLS + 1]);

#endif
