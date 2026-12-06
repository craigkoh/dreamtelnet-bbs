#include "draw.h"

#include "font_cp437.h"

#include <dc/video.h>
#include <string.h>

/* Composed in RAM, then copied to the framebuffer. The BIOS font syscall
   takes the G1-bus font lock on every glyph; this blit never calls it. */

static uint16_t frame[DRAW_H * DRAW_W];

static const uint8_t PALETTE[16][3] = {
    {0, 0, 0},       {170, 0, 0},     {0, 170, 0},     {170, 85, 0},
    {0, 0, 170},     {170, 0, 170},   {0, 170, 170},   {170, 170, 170},
    {85, 85, 85},    {255, 85, 85},   {85, 255, 85},   {255, 255, 85},
    {85, 85, 255},   {255, 85, 255},  {85, 255, 255},  {255, 255, 255}
};

static uint16_t pack(int rgb) {
    int r = PALETTE[rgb & 15][0];
    int g = PALETTE[rgb & 15][1];
    int b = PALETTE[rgb & 15][2];
    return (uint16_t)(((r & 0xf8) << 8) | ((g & 0xfc) << 3) | (b >> 3));
}

static int scheme_bg = 0;

/* Classic is a black terminal. Blue, amber, and green are optional menu
   schemes. The 16 ANSI colors inside a call stay the VGA palette. */
static const int SCHEME_BG[4] = {0, 4, 0, 0};

void draw_set_scheme(int scheme) {
    if(scheme < 0 || scheme > 3)
        scheme = 0;
    scheme_bg = SCHEME_BG[scheme];
}

static void glyph(int x, int y, unsigned char ch, uint16_t fg, uint16_t bg, int scale) {
    const uint8_t *rows;
    int row, col, sy, sx;

    if(scale < 1)
        scale = 1;
    if(x < 0 || y < 0 || x > DRAW_W - 8 * scale || y > DRAW_H - 16 * scale)
        return;
    rows = font_cp437[ch];
    for(row = 0; row < 16; row++) {
        uint8_t bits = rows[row];
        for(col = 0; col < 8; col++) {
            uint16_t color = (bits & (uint8_t)(1u << col)) ? fg : bg;
            for(sy = 0; sy < scale; sy++) {
                uint16_t *dest = frame + (y + row * scale + sy) * DRAW_W + x + col * scale;
                for(sx = 0; sx < scale; sx++)
                    dest[sx] = color;
            }
        }
    }
}

void draw_clear(void) {
    uint16_t margin = pack(scheme_bg);
    uint32_t i;
    for(i = 0; i < DRAW_W * DRAW_H; i++)
        frame[i] = margin;
}

void draw_fill(int x, int y, int w, int h, int color) {
    uint16_t packed = pack(color);
    int row, col;
    for(row = y; row < y + h && row < DRAW_H; row++) {
        if(row < 0)
            continue;
        for(col = x; col < x + w && col < DRAW_W; col++) {
            if(col >= 0)
                frame[row * DRAW_W + col] = packed;
        }
    }
}

void draw_text(int x, int y, const char *text, int fg, int bg) {
    uint16_t f = pack(fg);
    uint16_t b = pack(bg);
    while(text && *text && x <= DRAW_W - 8) {
        unsigned char ch = (unsigned char)*text++;
        if(ch < 32)
            ch = ' ';
        glyph(x, y, ch, f, b, 1);
        x += 8;
    }
}

int draw_text_width(const char *text, int scale) {
    if(scale < 1)
        scale = 1;
    return text ? (int)strlen(text) * 8 * scale : 0;
}

void draw_text_scale(int x, int y, const char *text, int fg, int bg, int scale) {
    uint16_t f = pack(fg);
    uint16_t b = pack(bg);
    if(scale < 1)
        scale = 1;
    while(text && *text && x <= DRAW_W - 8 * scale) {
        unsigned char ch = (unsigned char)*text++;
        if(ch < 32)
            ch = ' ';
        glyph(x, y, ch, f, b, scale);
        x += 8 * scale;
    }
}

void draw_terminal(const term_cell_t cells[TERM_ROWS][TERM_COLS],
                   int cursor_row, int cursor_col, int cursor_on, int blink_on) {
    int row, col;
    for(row = 0; row < TERM_ROWS; row++) {
        for(col = 0; col < TERM_COLS; col++) {
            const term_cell_t *cell = &cells[row][col];
            int fg = cell->fg & 15;
            int bg = cell->bg & 7;
            int invert = cursor_on && row == cursor_row && col == cursor_col;
            if((cell->attr & TERM_BLINK) && !blink_on)
                fg = bg;
            if(invert) {
                int swap = fg;
                fg = bg + 8;
                if(fg > 15)
                    fg = 15;
                bg = swap & 7;
                if(fg == bg)
                    fg = 15;
            }
            glyph(col * 8, DRAW_TERM_Y + row * 16, cell->ch, pack(fg), pack(bg), 1);
        }
    }
}

void draw_present(void) {
    vid_waitvbl();
    memcpy(vram_s, frame, sizeof(frame));
}
