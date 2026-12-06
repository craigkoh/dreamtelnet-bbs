#include "term.h"

#include <string.h>

enum { ST_NORM = 0, ST_ESC = 1, ST_CSI = 2 };

static const char EMSI[] = "**EMSI_IRQ8E08";
static const uint8_t CPR[] = {0x1b, '[', '2', '4', ';', '8', '0', 'R'};

static int fg_index(const term_t *term) {
    int fg = term->base_fg;
    if(term->bold && fg < 8)
        fg += 8;
    return fg;
}

static void clear_cell(term_t *term, term_cell_t *cell) {
    cell->ch = ' ';
    cell->fg = (uint8_t)fg_index(term);
    cell->bg = (uint8_t)term->bg;
    cell->attr = 0;
}

static void clear_row(term_t *term, int row) {
    int col;
    for(col = 0; col < TERM_COLS; col++)
        clear_cell(term, &term->cell[row][col]);
}

static void clear_all(term_t *term) {
    int row;
    for(row = 0; row < TERM_ROWS; row++)
        clear_row(term, row);
    term->blink_used = 0;
}

static void push_history(term_t *term) {
    memcpy(term->hist[term->hist_next], term->cell[0], sizeof(term->cell[0]));
    term->hist_next = (term->hist_next + 1) % TERM_HIST;
    if(term->hist_count < TERM_HIST)
        term->hist_count++;
}

static void scroll_up(term_t *term) {
    push_history(term);
    memmove(term->cell[0], term->cell[1], sizeof(term->cell[0]) * (TERM_ROWS - 1));
    clear_row(term, TERM_ROWS - 1);
}

static void linefeed(term_t *term) {
    term->wrap_pending = 0;
    if(term->row < TERM_ROWS - 1)
        term->row++;
    else
        scroll_up(term);
    term->dirty = 1;
}

static void carriage(term_t *term) {
    term->col = 0;
    term->wrap_pending = 0;
}

static void queue_tx(term_t *term, const uint8_t *data, int length) {
    if(term->tx_len + length > (int)sizeof(term->tx))
        return;
    memcpy(term->tx + term->tx_len, data, (size_t)length);
    term->tx_len += length;
}

static void put_graphic(term_t *term, uint8_t ch) {
    term_cell_t *cell;

    if(term->wrap_pending && term->autowrap) {
        carriage(term);
        linefeed(term);
    }
    cell = &term->cell[term->row][term->col];
    cell->ch = ch;
    cell->fg = (uint8_t)fg_index(term);
    cell->bg = (uint8_t)term->bg;
    cell->attr = term->blink ? TERM_BLINK : 0;
    if(term->blink)
        term->blink_used = 1;
    if(term->col < TERM_COLS - 1)
        term->col++;
    else if(term->autowrap)
        term->wrap_pending = 1;
    term->dirty = 1;
}

static void erase_display(term_t *term, int mode) {
    int row, col;
    if(mode == 2 || mode == 3) {
        clear_all(term);
        term->dirty = 1;
        return;
    }
    for(row = 0; row < TERM_ROWS; row++) {
        for(col = 0; col < TERM_COLS; col++) {
            int after = row > term->row || (row == term->row && col >= term->col);
            int before = row < term->row || (row == term->row && col <= term->col);
            if((mode == 0 && after) || (mode == 1 && before))
                clear_cell(term, &term->cell[row][col]);
        }
    }
    term->dirty = 1;
}

static void erase_line(term_t *term, int mode) {
    int col;
    for(col = 0; col < TERM_COLS; col++) {
        if(mode == 2 || (mode == 0 && col >= term->col) || (mode == 1 && col <= term->col))
            clear_cell(term, &term->cell[term->row][col]);
    }
    term->dirty = 1;
}

static int clamp_pos(int value, int limit) {
    if(value < 1)
        value = 1;
    if(value > limit)
        value = limit;
    return value;
}

static int param_or(const term_t *term, int index, int fallback) {
    if(index >= term->csi_n)
        return fallback;
    if(term->csi_param[index] <= 0)
        return fallback;
    return term->csi_param[index];
}

static void sgr(term_t *term) {
    int i;
    if(term->csi_n == 0 || (term->csi_n == 1 && term->csi_param[0] == 0 && !term->csi_in_num)) {
        /* ESC[m and ESC[0m both reset. csi_in_num is cleared before we get here,
           so a lone 0 and an empty parameter are both reset when it is the only
           value. Additional parameters are applied below, including a later 0. */
    }
    for(i = 0; i < term->csi_n; i++) {
        int param = term->csi_param[i];
        if(param == 0) {
            term->base_fg = 7;
            term->bg = 0;
            term->bold = 0;
            term->blink = 0;
        }
        else if(param == 1)
            term->bold = 1;
        else if(param == 22)
            term->bold = 0;
        else if(param == 5)
            term->blink = 1;
        else if(param == 25)
            term->blink = 0;
        else if(param >= 30 && param <= 37)
            term->base_fg = param - 30;
        else if(param == 39)
            term->base_fg = 7;
        else if(param >= 40 && param <= 47)
            term->bg = param - 40;
        else if(param == 49)
            term->bg = 0;
    }
}

static void csi_final(term_t *term, uint8_t final) {
    int n, row, col;

    if(term->csi_n < 8)
        term->csi_param[term->csi_n++] = term->csi_in_num ? term->csi_current : 0;

    if(term->csi_priv) {
        if(final == 'h' || final == 'l') {
            for(n = 0; n < term->csi_n; n++) {
                if(term->csi_param[n] == 7)
                    term->autowrap = final == 'h';
            }
        }
        return;
    }

    switch(final) {
        case 'm':
            sgr(term);
            break;
        case 'H':
        case 'f':
            row = clamp_pos(param_or(term, 0, 1), TERM_ROWS);
            col = clamp_pos(param_or(term, 1, 1), TERM_COLS);
            term->row = row - 1;
            term->col = col - 1;
            term->wrap_pending = 0;
            break;
        case 'A':
            n = param_or(term, 0, 1);
            term->row -= n;
            if(term->row < 0)
                term->row = 0;
            term->wrap_pending = 0;
            break;
        case 'B':
            n = param_or(term, 0, 1);
            term->row += n;
            if(term->row >= TERM_ROWS)
                term->row = TERM_ROWS - 1;
            term->wrap_pending = 0;
            break;
        case 'C':
            n = param_or(term, 0, 1);
            term->col += n;
            if(term->col >= TERM_COLS)
                term->col = TERM_COLS - 1;
            term->wrap_pending = 0;
            break;
        case 'D':
            n = param_or(term, 0, 1);
            term->col -= n;
            if(term->col < 0)
                term->col = 0;
            term->wrap_pending = 0;
            break;
        case 'J':
            erase_display(term, term->csi_n ? term->csi_param[0] : 0);
            break;
        case 'K':
            erase_line(term, term->csi_n ? term->csi_param[0] : 0);
            break;
        case 's':
            term->saved_row = term->row;
            term->saved_col = term->col;
            break;
        case 'u':
            term->row = term->saved_row;
            term->col = term->saved_col;
            term->wrap_pending = 0;
            break;
        case 'n':
            if(term->csi_n && term->csi_param[0] == 6)
                queue_tx(term, CPR, (int)sizeof(CPR));
            break;
        default:
            break;
    }
}

static void enter_csi(term_t *term) {
    memset(term->csi_param, 0, sizeof(term->csi_param));
    term->csi_n = 0;
    term->csi_current = 0;
    term->csi_in_num = 0;
    term->csi_priv = 0;
    term->state = ST_CSI;
}

static void put_byte(term_t *term, uint8_t byte) {
    if(term->state == ST_ESC) {
        if(byte == '[')
            enter_csi(term);
        else if(byte != 0x1b)
            term->state = ST_NORM;
        return;
    }

    if(term->state == ST_CSI) {
        if(byte == 0x1b) {
            term->state = ST_ESC;
            return;
        }
        if(byte == '!' && term->csi_n == 0 && !term->csi_in_num && !term->csi_priv) {
            /* Remote Access RIP detect. It is not a CSI command. */
            term->state = ST_NORM;
            return;
        }
        if(byte == '?' && term->csi_n == 0 && !term->csi_in_num) {
            term->csi_priv = 1;
            return;
        }
        if(byte >= '0' && byte <= '9') {
            if(term->csi_current < 1000)
                term->csi_current = term->csi_current * 10 + (byte - '0');
            term->csi_in_num = 1;
            return;
        }
        if(byte == ';') {
            if(term->csi_n < 8)
                term->csi_param[term->csi_n++] = term->csi_in_num ? term->csi_current : 0;
            term->csi_current = 0;
            term->csi_in_num = 0;
            return;
        }
        if(byte >= 0x40 && byte <= 0x7e) {
            csi_final(term, byte);
            term->state = ST_NORM;
            return;
        }
        if(byte < 0x20) {
            term->state = ST_NORM;
            put_byte(term, byte);
            return;
        }
        /* Other intermediates (0x20-0x2F) are ignored until a final byte. */
        return;
    }

    switch(byte) {
        case 0x1b:
            term->state = ST_ESC;
            break;
        case 0x0c:
            clear_all(term);
            term->row = 0;
            term->col = 0;
            term->wrap_pending = 0;
            term->dirty = 1;
            break;
        case 0x0d:
            carriage(term);
            break;
        case 0x0a:
            linefeed(term);
            break;
        case 0x08:
            if(term->col > 0)
                term->col--;
            term->wrap_pending = 0;
            break;
        case 0x09:
            term->wrap_pending = 0;
            term->col = (term->col + 8) & ~7;
            if(term->col >= TERM_COLS)
                term->col = TERM_COLS - 1;
            break;
        case 0x07:
            break;
        default:
            if(byte < 0x20)
                break;
            put_graphic(term, byte);
            break;
    }
}

static void feed_one(term_t *term, uint8_t byte) {
    if(term->state == ST_NORM) {
        if(byte == (uint8_t)EMSI[term->emsi_i]) {
            term->emsi_i++;
            if(EMSI[term->emsi_i] == '\0')
                term->emsi_i = 0;
            return;
        }
        if(term->emsi_i) {
            int matched = term->emsi_i;
            int i;
            term->emsi_i = 0;
            for(i = 0; i < matched; i++)
                put_byte(term, (uint8_t)EMSI[i]);
        }
    }
    else if(term->emsi_i) {
        int matched = term->emsi_i;
        int i;
        term->emsi_i = 0;
        for(i = 0; i < matched; i++)
            put_byte(term, (uint8_t)EMSI[i]);
    }
    put_byte(term, byte);
}

static int cp437_for(uint32_t cp) {
    static const uint16_t box[] = {
        0x2500, 0xC4, 0x2502, 0xB3, 0x250C, 0xDA, 0x2510, 0xBF,
        0x2514, 0xC0, 0x2518, 0xD9, 0x251C, 0xC3, 0x2524, 0xB4,
        0x252C, 0xC2, 0x2534, 0xC1, 0x253C, 0xC5, 0x2550, 0xCD,
        0x2551, 0xBA, 0x2552, 0xD5, 0x2553, 0xD6, 0x2554, 0xC9,
        0x2555, 0xB8, 0x2556, 0xB7, 0x2557, 0xBB, 0x2558, 0xD4,
        0x2559, 0xD3, 0x255A, 0xC8, 0x255B, 0xBE, 0x255C, 0xBD,
        0x255D, 0xBC, 0x255E, 0xC6, 0x255F, 0xC7, 0x2560, 0xCC,
        0x2561, 0xB5, 0x2562, 0xB6, 0x2563, 0xB9, 0x2564, 0xD1,
        0x2565, 0xD2, 0x2566, 0xCB, 0x2567, 0xCF, 0x2568, 0xD0,
        0x2569, 0xCA, 0x256A, 0xD8, 0x256B, 0xD7, 0x256C, 0xCE,
        0x2580, 0xDF, 0x2584, 0xDC, 0x2588, 0xDB, 0x258C, 0xDD,
        0x2590, 0xDE, 0x2591, 0xB0, 0x2592, 0xB1, 0x2593, 0xB2,
        0x25A0, 0xFE, 0x2022, 0x07, 0x203C, 0x13, 0x2190, 0x1B,
        0x2191, 0x18, 0x2192, 0x1A, 0x2193, 0x19, 0x2219, 0xF9,
        0x221A, 0xFB, 0x2261, 0xF0
    };
    size_t i;
    for(i = 0; i < sizeof(box) / sizeof(box[0]); i += 2) {
        if(box[i] == cp)
            return box[i + 1];
    }
    return -1;
}

static int zero_width(uint32_t cp) {
    if(cp == 0xFEFF || cp == 0x180E || cp == 0x2060)
        return 1;
    if(cp >= 0x200B && cp <= 0x200F)
        return 1;
    if(cp >= 0x202A && cp <= 0x202E)
        return 1;
    if(cp >= 0x2061 && cp <= 0x2064)
        return 1;
    if(cp >= 0x2066 && cp <= 0x2069)
        return 1;
    if(cp >= 0xFE00 && cp <= 0xFE0F)
        return 1;
    return 0;
}

static void flush_utf_raw(term_t *term) {
    int i, n = term->utf_len;
    term->utf_len = 0;
    term->utf_need = 0;
    for(i = 0; i < n; i++)
        feed_one(term, term->utf_buf[i]);
}

static void finish_utf(term_t *term) {
    uint32_t cp = 0;
    int mapped;
    const uint8_t *b = term->utf_buf;
    int need = term->utf_need;

    if(need == 3)
        cp = ((uint32_t)(b[0] & 0x0f) << 12) | ((uint32_t)(b[1] & 0x3f) << 6) |
             (uint32_t)(b[2] & 0x3f);
    else if(need == 4)
        cp = ((uint32_t)(b[0] & 0x07) << 18) | ((uint32_t)(b[1] & 0x3f) << 12) |
             ((uint32_t)(b[2] & 0x3f) << 6) | (uint32_t)(b[3] & 0x3f);
    if((need == 3 && (cp < 0x800 || (b[0] == 0xE0 && b[1] < 0xA0) ||
                      (b[0] == 0xED && b[1] >= 0xA0))) ||
       (need == 4 && (cp < 0x10000 || cp > 0x10FFFF ||
                      (b[0] == 0xF0 && b[1] < 0x90) ||
                      (b[0] == 0xF4 && b[1] >= 0x90) || b[0] > 0xF4))) {
        flush_utf_raw(term);
        return;
    }
    term->utf_len = 0;
    term->utf_need = 0;
    if(zero_width(cp))
        return;
    mapped = cp437_for(cp);
    if(mapped >= 0)
        put_graphic(term, (uint8_t)mapped);
}

static int utf_lead_len(uint8_t byte) {
    /* Two-byte UTF-8 is also legal CP437 art (for example C2 BF is a
       corner). Only 3-byte and 4-byte sequences are treated as Unicode. */
    if(byte >= 0xE0 && byte <= 0xEF)
        return 3;
    if(byte >= 0xF0 && byte <= 0xF4)
        return 4;
    return 0;
}

static void take_byte(term_t *term, uint8_t byte) {
    int need;
    if(term->state != ST_NORM) {
        if(term->utf_len)
            flush_utf_raw(term);
        feed_one(term, byte);
        return;
    }
    if(term->utf_len) {
        if((byte & 0xC0) == 0x80) {
            term->utf_buf[term->utf_len++] = byte;
            if(term->utf_len == term->utf_need)
                finish_utf(term);
            return;
        }
        flush_utf_raw(term);
    }
    need = utf_lead_len(byte);
    if(need) {
        term->utf_buf[0] = byte;
        term->utf_len = 1;
        term->utf_need = need;
        return;
    }
    feed_one(term, byte);
}

void term_init(term_t *term) {
    memset(term, 0, sizeof(*term));
    term->base_fg = 7;
    term->autowrap = 1;
    clear_all(term);
    term->dirty = 1;
}

void term_release_hold(term_t *term) {
    int matched, i;
    if(term->utf_len)
        flush_utf_raw(term);
    if(!term->emsi_i || term->state != ST_NORM) {
        term->cursor_row = term->row;
        term->cursor_col = term->col;
        return;
    }
    matched = term->emsi_i;
    term->emsi_i = 0;
    for(i = 0; i < matched; i++)
        put_byte(term, (uint8_t)EMSI[i]);
    term->cursor_row = term->row;
    term->cursor_col = term->col;
}

void term_feed(term_t *term, const uint8_t *data, size_t length) {
    size_t i;
    for(i = 0; i < length; i++)
        take_byte(term, data[i]);
    term->cursor_row = term->row;
    term->cursor_col = term->col;
}

int term_take_tx(term_t *term, uint8_t *dest, size_t capacity) {
    int length = term->tx_len;
    if(length <= 0)
        return 0;
    if((size_t)length > capacity)
        length = (int)capacity;
    memcpy(dest, term->tx, (size_t)length);
    if(length < term->tx_len)
        memmove(term->tx, term->tx + length, (size_t)(term->tx_len - length));
    term->tx_len -= length;
    return length;
}

void term_scroll_view(term_t *term, int delta) {
    term->view_offset += delta;
    if(term->view_offset < 0)
        term->view_offset = 0;
    if(term->view_offset > term->hist_count)
        term->view_offset = term->hist_count;
    term->dirty = 1;
}

void term_view_live(term_t *term) {
    if(term->view_offset) {
        term->view_offset = 0;
        term->dirty = 1;
    }
}

int term_visible(const term_t *term, term_cell_t out[TERM_ROWS][TERM_COLS]) {
    int offset = term->view_offset;
    int start, i;

    if(offset < 0)
        offset = 0;
    if(offset > term->hist_count)
        offset = term->hist_count;
    start = term->hist_count - offset;
    for(i = 0; i < TERM_ROWS; i++) {
        int index = start + i;
        if(index < term->hist_count) {
            int slot = term->hist_next - term->hist_count + index;
            while(slot < 0)
                slot += TERM_HIST;
            slot %= TERM_HIST;
            memcpy(out[i], term->hist[slot], sizeof(out[i]));
        }
        else {
            memcpy(out[i], term->cell[index - term->hist_count], sizeof(out[i]));
        }
    }
    return offset > 0;
}

void term_row_text(const term_t *term, int row, char out[TERM_COLS + 1]) {
    int col;
    if(row < 0 || row >= TERM_ROWS) {
        out[0] = '\0';
        return;
    }
    for(col = 0; col < TERM_COLS; col++)
        out[col] = (char)term->cell[row][col].ch;
    out[TERM_COLS] = '\0';
}

int term_live_contains(const term_t *term, const char *needle) {
    char flat[TERM_ROWS * TERM_COLS + 1];
    char lower_flat[sizeof(flat)];
    char lower_needle[80];
    size_t n, i, row, col;

    if(!needle || !needle[0])
        return 0;
    n = strlen(needle);
    if(n >= sizeof(lower_needle))
        return 0;
    i = 0;
    for(row = 0; row < TERM_ROWS; row++) {
        for(col = 0; col < TERM_COLS; col++) {
            unsigned char ch = term->cell[row][col].ch;
            if(ch >= 'A' && ch <= 'Z')
                ch = (unsigned char)(ch - 'A' + 'a');
            flat[i++] = (char)ch;
        }
    }
    flat[i] = '\0';
    for(i = 0; i < n; i++) {
        unsigned char ch = (unsigned char)needle[i];
        if(ch >= 'A' && ch <= 'Z')
            ch = (unsigned char)(ch - 'A' + 'a');
        lower_needle[i] = (char)ch;
    }
    lower_needle[n] = '\0';
    memcpy(lower_flat, flat, sizeof(flat));
    return strstr(lower_flat, lower_needle) != NULL;
}
