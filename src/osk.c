#include "osk.h"
#include "draw.h"

#include <string.h>

static const char *const LOWER_ROWS[] = {
    "1234567890",
    "qwertyuiop",
    "asdfghjkl;",
    "zxcvbnm,./"
};

static const char *const UPPER_ROWS[] = {
    "!@#$%^&*()",
    "QWERTYUIOP",
    "ASDFGHJKL:",
    "ZXCVBNM<>?"
};

enum { OSK_ROWS = 4, OSK_CMD = 4 };

static const char *const CMDS[] = {"Shift", "Space", "Enter", "Back"};

static int row_len(const osk_t *osk, int row) {
    if(row < 0)
        return 0;
    if(row < OSK_ROWS)
        return (int)strlen(osk->shift ? UPPER_ROWS[row] : LOWER_ROWS[row]);
    if(row == OSK_ROWS)
        return OSK_CMD;
    return 0;
}

void osk_init(osk_t *osk) {
    memset(osk, 0, sizeof(*osk));
}

static void clamp_col(osk_t *osk) {
    int n = row_len(osk, osk->row);
    if(osk->row < 0)
        osk->row = 0;
    if(osk->row > OSK_ROWS)
        osk->row = OSK_ROWS;
    if(n < 1)
        n = 1;
    if(osk->col < 0)
        osk->col = 0;
    if(osk->col >= n)
        osk->col = n - 1;
}

int osk_handle(osk_t *osk, const input_event_t *event, unsigned char *byte) {
    int n;
    if(!osk->open)
        return OSK_NONE;
    *byte = 0;
    if(event->kind == INPUT_ESC || event->kind == INPUT_BACK ||
       event->kind == INPUT_Y) {
        osk->open = 0;
        return OSK_CLOSE;
    }
    if(event->kind == INPUT_UP)
        osk->row--;
    else if(event->kind == INPUT_DOWN)
        osk->row++;
    else if(event->kind == INPUT_LEFT)
        osk->col--;
    else if(event->kind == INPUT_RIGHT)
        osk->col++;
    else if(event->kind != INPUT_CONNECT && event->kind != INPUT_ENTER)
        return OSK_USED;
    else {
        n = row_len(osk, osk->row);
        clamp_col(osk);
        if(osk->col < 0 || osk->col >= n)
            return OSK_USED;
        if(osk->row < OSK_ROWS) {
            const char *row = osk->shift ? UPPER_ROWS[osk->row] : LOWER_ROWS[osk->row];
            *byte = (unsigned char)row[osk->col];
            return OSK_CHAR;
        }
        if(osk->col == 0) {
            osk->shift = !osk->shift;
            return OSK_USED;
        }
        if(osk->col == 1) {
            *byte = ' ';
            return OSK_CHAR;
        }
        if(osk->col == 2)
            return OSK_ENTER;
        return OSK_BACKSPACE;
    }
    clamp_col(osk);
    return OSK_USED;
}

void osk_draw(const osk_t *osk) {
    int row, col, y = 292;
    if(!osk->open)
        return;
    draw_fill(16, 276, 608, 168, 0);
    draw_text(24, 280, "On-screen keyboard", 14, 0);
    for(row = 0; row < OSK_ROWS; row++) {
        const char *text = osk->shift ? UPPER_ROWS[row] : LOWER_ROWS[row];
        int n = (int)strlen(text);
        int x = 40 + (10 - n) * 28;
        for(col = 0; col < n; col++) {
            char key[2] = {text[col], 0};
            int on = row == osk->row && col == osk->col;
            if(on)
                draw_fill(x - 4, y - 2, 24, 18, 1);
            draw_text(x, y, key, on ? 15 : 7, on ? 1 : 0);
            x += 56;
        }
        y += 22;
    }
    for(col = 0; col < OSK_CMD; col++) {
        int on = osk->row == OSK_ROWS && osk->col == col;
        int x = 40 + col * 140;
        if(on)
            draw_fill(x - 4, y - 2, 120, 18, 1);
        draw_text(x, y, CMDS[col], on ? 14 : 7, on ? 1 : 0);
    }
    draw_text(24, 424, "A types. B closes. Shift is the first key.", 8, 0);
}
