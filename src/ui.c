#include "ui.h"
#include "draw.h"
#include "sound.h"

#include <stdio.h>
#include <string.h>

typedef struct face {
    int bg, title, text, dim, accent, warn, sel_bg, sel_fg;
} face_t;

static const face_t FACES[4] = {
    {0, 14, 15, 8, 11, 9, 1, 15},
    {4, 14, 15, 7, 11, 9, 15, 4},
    {0, 11, 11, 3, 14, 9, 3, 0},
    {0, 10, 15, 2, 10, 9, 2, 15}
};

enum {
    SET_COLOR = 0,
    SET_ECHO,
    SET_BACKSPACE,
    SET_QUIET,
    SET_SOUND
#ifdef DREAMTELNET_MODEM
    , SET_NETWORK
#endif
};

static const char *const TITLE_ITEMS[] = {
    "Call", "Phone Book", "Settings", "About"
};

static const face_t *face(const book_t *book) {
    int scheme = book->scheme;
    if(scheme < 0 || scheme > SCHEME_GREEN)
        scheme = SCHEME_CLASSIC;
    draw_set_scheme(scheme);
    return &FACES[scheme];
}

static void center(int y, const char *text, int fg, int bg, int scale) {
    int x = (DRAW_W - draw_text_width(text, scale)) / 2;
    if(x < 8)
        x = 8;
    draw_text_scale(x, y, text, fg, bg, scale);
}

static void footer(const face_t *colors, const char *text) {
    draw_text(16, 448, text, colors->dim, colors->bg);
}

static void double_frame(int x, int y, int w, int h, int color) {
    draw_fill(x, y, w, 2, color);
    draw_fill(x, y + h - 2, w, 2, color);
    draw_fill(x, y, 2, h, color);
    draw_fill(x + w - 2, y, 2, h, color);
    draw_fill(x + 5, y + 5, w - 10, 2, color);
    draw_fill(x + 5, y + h - 7, w - 10, 2, color);
    draw_fill(x + 5, y + 5, 2, h - 10, color);
    draw_fill(x + w - 7, y + 5, 2, h - 10, color);
}

static int set_count(void) {
#ifdef DREAMTELNET_MODEM
    return 6;
#else
    return 5;
#endif
}

static int set_id(int field) {
#ifdef DREAMTELNET_MODEM
    static const int ids[] = {
        SET_COLOR, SET_ECHO, SET_BACKSPACE, SET_QUIET, SET_SOUND, SET_NETWORK
    };
#else
    static const int ids[] = {
        SET_COLOR, SET_ECHO, SET_BACKSPACE, SET_QUIET, SET_SOUND
    };
#endif
    if(field < 0 || field >= set_count())
        return SET_COLOR;
    return ids[field];
}

static char *active_field(ui_t *ui) {
    switch(ui->field) {
        case 1: return ui->host;
        case 2: return ui->port;
        case 3: return ui->note;
        default: return ui->name;
    }
}

static int field_max(int field) {
    switch(field) {
        case 1: return 59;
        case 2: return 5;
        case 3: return 35;
        default: return 27;
    }
}

static int field_ok(int field, unsigned char ch) {
    if(field == 2)
        return ch >= '0' && ch <= '9';
    if(field == 1)
        return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
               (ch >= '0' && ch <= '9') || ch == '.' || ch == '-' || ch == '_';
    return ch >= 32 && ch < 127;
}

static void type_char(ui_t *ui, unsigned char ch) {
    char *field = active_field(ui);
    int max = field_max(ui->field);
    int len = (int)strlen(field);
    if(!field_ok(ui->field, ch) || len >= max || ui->cursor > len)
        return;
    memmove(field + ui->cursor + 1, field + ui->cursor, (size_t)(len - ui->cursor + 1));
    field[ui->cursor++] = (char)ch;
    ui->dirty = 1;
}

static void backspace_field(ui_t *ui) {
    char *field = active_field(ui);
    int len = (int)strlen(field);
    if(ui->cursor <= 0 || ui->cursor > len)
        return;
    memmove(field + ui->cursor - 1, field + ui->cursor, (size_t)(len - ui->cursor + 1));
    ui->cursor--;
    ui->dirty = 1;
}

static int port_value(const char *text) {
    int value = 0, i;
    if(!text[0])
        return 0;
    for(i = 0; text[i]; i++) {
        if(text[i] < '0' || text[i] > '9')
            return 0;
        value = value * 10 + text[i] - '0';
        if(value > 65535)
            return 0;
    }
    return value;
}

static void save_edit(ui_t *ui, book_t *book) {
    pb_entry_t *entry;
    int port = port_value(ui->port);
    if(!ui->name[0] || !ui->host[0] || !port) {
        snprintf(ui->status, sizeof(ui->status), "Need a name, a host or IP, and a port.");
        ui->dirty = 1;
        return;
    }
    if(ui->editing_new) {
        if(book->count >= PB_MAX) {
            snprintf(ui->status, sizeof(ui->status), "The phone book is full.");
            ui->dirty = 1;
            return;
        }
        ui->editing_index = book->count++;
    }
    entry = &book->entry[ui->editing_index];
    memset(entry, 0, sizeof(*entry));
    snprintf(entry->name, sizeof(entry->name), "%s", ui->name);
    snprintf(entry->host, sizeof(entry->host), "%s", ui->host);
    snprintf(entry->note, sizeof(entry->note), "%s", ui->note);
    entry->port = (uint16_t)port;
    if(strcmp(entry->host, "bbs.windowssourcebbs.com") == 0 && entry->port == 2323)
        entry->flags = PB_FLAG_QUIRKS;
    book->dirty = 1;
    ui->screen = SCR_BOOK;
    ui->list_i = ui->editing_index;
    ui->status[0] = '\0';
    ui->dirty = 1;
}

void ui_open_edit(ui_t *ui, const book_t *book, int index, int is_new) {
    const pb_entry_t *entry;
    ui->editing_new = is_new;
    ui->editing_index = index;
    ui->field = 0;
    ui->cursor = 0;
    ui->confirm = 0;
    if(is_new || index < 0 || index >= book->count) {
        ui->name[0] = ui->host[0] = ui->note[0] = '\0';
        snprintf(ui->port, sizeof(ui->port), "23");
    }
    else {
        entry = &book->entry[index];
        snprintf(ui->name, sizeof(ui->name), "%s", entry->name);
        snprintf(ui->host, sizeof(ui->host), "%s", entry->host);
        snprintf(ui->note, sizeof(ui->note), "%s", entry->note);
        snprintf(ui->port, sizeof(ui->port), "%u", entry->port);
    }
    ui->cursor = (int)strlen(ui->name);
    ui->screen = SCR_EDIT;
    ui->status[0] = '\0';
    ui->dirty = 1;
}

static void keep_visible(ui_t *ui) {
    if(ui->list_i < ui->list_scroll)
        ui->list_scroll = ui->list_i;
    if(ui->list_i >= ui->list_scroll + 10)
        ui->list_scroll = ui->list_i - 9;
    if(ui->list_scroll < 0)
        ui->list_scroll = 0;
}

void ui_init(ui_t *ui) {
    memset(ui, 0, sizeof(*ui));
    ui->dirty = 1;
}

int ui_handle(ui_t *ui, book_t *book, const input_event_t *event) {
    int count = book->count;

    if(ui->screen == SCR_TITLE) {
        if(event->kind == INPUT_UP) {
            ui->menu = (ui->menu + 3) % 4;
            ui->dirty = 1;
        }
        else if(event->kind == INPUT_DOWN) {
            ui->menu = (ui->menu + 1) % 4;
            ui->dirty = 1;
        }
        else if(event->kind == INPUT_ENTER || event->kind == INPUT_CONNECT) {
            if(ui->menu == 0) {
                if(count < 1)
                    return UI_NONE;
                ui->call_index = book->def_index;
                return UI_CALL;
            }
            if(ui->menu == 1)
                ui->screen = SCR_BOOK;
            else if(ui->menu == 2) {
                ui->screen = SCR_SETTINGS;
                ui->field = 0;
            }
            else
                ui->screen = SCR_ABOUT;
            ui->status[0] = '\0';
            ui->dirty = 1;
        }
        else if(event->kind == INPUT_QUIT)
            return UI_QUIT;
        return UI_NONE;
    }

    if(ui->screen == SCR_BOOK && ui->confirm) {
        int yes = event->kind == INPUT_CONNECT || event->kind == INPUT_ENTER ||
                  (event->kind == INPUT_CHAR && (event->byte == 'y' || event->byte == 'Y'));
        if(yes && ui->confirm == 2) {
            book_restore_entries(book);
            ui->list_i = 0;
            ui->list_scroll = 0;
            snprintf(ui->status, sizeof(ui->status), "Built-in boards restored.");
        }
        else if(yes) {
            int deleted = ui->list_i;
            if(deleted >= 0 && deleted < count) {
                memmove(&book->entry[deleted], &book->entry[deleted + 1],
                        (size_t)(count - deleted - 1) * sizeof(book->entry[0]));
                book->count--;
                if(book->def_index == deleted)
                    book->def_index = book->count ? deleted % book->count : 0;
                else if(book->def_index > deleted)
                    book->def_index--;
                if(ui->list_i >= book->count)
                    ui->list_i = book->count ? book->count - 1 : 0;
                book->dirty = 1;
            }
        }
        ui->confirm = 0;
        ui->dirty = 1;
        return UI_NONE;
    }

    if(event->kind == INPUT_ESC || event->kind == INPUT_BACK) {
        ui->screen = ui->screen == SCR_EDIT ? SCR_BOOK : SCR_TITLE;
        ui->confirm = 0;
        ui->dirty = 1;
        return UI_NONE;
    }

    if(ui->screen == SCR_BOOK) {
        if(event->kind == INPUT_CHAR && (event->byte == 'b' || event->byte == 'B') ||
           event->kind == INPUT_LTRIG) {
            int before = book->count;
            book_add_builtins(book);
            if(book->count == 0)
                ui->list_i = 0;
            snprintf(ui->status, sizeof(ui->status),
                     book->count > before ? "Added the missing built-in boards." :
                     "The built-in boards are already in the book.");
            ui->dirty = 1;
            return UI_NONE;
        }
        if(event->kind == INPUT_CHAR && (event->byte == 'r' || event->byte == 'R') ||
           event->kind == INPUT_RTRIG) {
            ui->confirm = 2;
            ui->dirty = 1;
            return UI_NONE;
        }
        if(count < 1) {
            if(event->kind == INPUT_CHAR && (event->byte == 'n' || event->byte == 'N'))
                ui_open_edit(ui, book, -1, 1);
            return UI_NONE;
        }
        if(event->kind == INPUT_UP && ui->list_i > 0) {
            ui->list_i--;
            keep_visible(ui);
            ui->dirty = 1;
        }
        else if(event->kind == INPUT_DOWN && ui->list_i + 1 < count) {
            ui->list_i++;
            keep_visible(ui);
            ui->dirty = 1;
        }
        else if(event->kind == INPUT_ENTER || event->kind == INPUT_CONNECT) {
            ui->call_index = ui->list_i;
            return UI_CALL;
        }
        else if(event->kind == INPUT_X ||
                (event->kind == INPUT_CHAR && (event->byte == 'e' || event->byte == 'E')))
            ui_open_edit(ui, book, ui->list_i, 0);
        else if(event->kind == INPUT_CHAR && (event->byte == 'n' || event->byte == 'N')) {
            if(count >= PB_MAX)
                snprintf(ui->status, sizeof(ui->status), "The phone book is full.");
            else
                ui_open_edit(ui, book, -1, 1);
            ui->dirty = 1;
        }
        else if(event->kind == INPUT_Y || event->kind == INPUT_DELETE)
            ui->confirm = ui->dirty = 1;
        else if(event->kind == INPUT_QUIT ||
                (event->kind == INPUT_CHAR && (event->byte == 'd' || event->byte == 'D'))) {
            book->def_index = ui->list_i;
            book->dirty = 1;
            ui->dirty = 1;
        }
        return UI_NONE;
    }

    if(ui->screen == SCR_EDIT) {
        if(event->kind == INPUT_UP || event->kind == INPUT_DOWN || event->kind == INPUT_TAB) {
            int step = event->kind == INPUT_UP ? 3 : 1;
            ui->field = (ui->field + step) % 4;
            ui->cursor = (int)strlen(active_field(ui));
            ui->dirty = 1;
        }
        else if(event->kind == INPUT_LEFT && ui->cursor > 0) {
            ui->cursor--;
            ui->dirty = 1;
        }
        else if(event->kind == INPUT_RIGHT && ui->cursor < (int)strlen(active_field(ui))) {
            ui->cursor++;
            ui->dirty = 1;
        }
        else if(event->kind == INPUT_BACKSPACE || event->kind == INPUT_DELETE)
            backspace_field(ui);
        else if(event->kind == INPUT_CHAR)
            type_char(ui, event->byte);
        else if(event->kind == INPUT_ENTER || event->kind == INPUT_CONNECT)
            save_edit(ui, book);
        return UI_NONE;
    }

    if(ui->screen == SCR_SETTINGS) {
        if(event->kind == INPUT_UP)
            ui->field = (ui->field + set_count() - 1) % set_count();
        else if(event->kind == INPUT_DOWN)
            ui->field = (ui->field + 1) % set_count();
        else if(event->kind == INPUT_LEFT || event->kind == INPUT_RIGHT) {
            int dir = event->kind == INPUT_RIGHT ? 1 : -1;
            switch(set_id(ui->field)) {
                case SET_COLOR:
                    book->scheme = (book->scheme + dir + 4) % 4;
                    break;
                case SET_ECHO:
                    book->local_echo = !book->local_echo;
                    break;
                case SET_BACKSPACE:
                    book->backspace_is_del = !book->backspace_is_del;
                    break;
                case SET_QUIET:
                    book->quiet = (book->quiet + dir + 4) % 4;
                    break;
                case SET_SOUND:
                    book->sound = !book->sound;
                    if(book->sound)
                        sound_chime();
                    else
                        sound_stop();
                    break;
#ifdef DREAMTELNET_MODEM
                case SET_NETWORK:
                    book->net_pref = (book->net_pref + dir + 3) % 3;
                    break;
#endif
                default:
                    break;
            }
            book->dirty = 1;
        }
        ui->dirty = 1;
        return UI_NONE;
    }

    return UI_NONE;
}

static void draw_title(const ui_t *ui, const book_t *book, const face_t *colors) {
    const pb_entry_t *def = book->count ? &book->entry[book->def_index] : NULL;
    char line[80];
    char bar[24];
    int i, y = 220;
    double_frame(64, 12, 512, 168, colors->title);
    center(32, "DREAMTELNET", colors->title, colors->bg, 3);
    center(88, "BBS", colors->accent, colors->bg, 2);
    for(i = 0; i < 17; i++)
        bar[i] = (char)0xCD;
    bar[17] = '\0';
    center(132, bar, colors->accent, colors->bg, 1);
    snprintf(line, sizeof(line), "v%s", APP_VERSION);
    center(188, line, colors->dim, colors->bg, 1);
    for(i = 0; i < 4; i++) {
        int on = i == ui->menu;
        center(y, TITLE_ITEMS[i], on ? colors->sel_fg : colors->text,
               on ? colors->sel_bg : colors->bg, 1);
        y += 28;
    }
    if(def && ui->menu == 0) {
        snprintf(line, sizeof(line), "Calls %s", def->name);
        center(380, line, colors->dim, colors->bg, 1);
    }
    footer(colors, "Up Down move    A or Enter selects    Start quits");
}

static void draw_book(const ui_t *ui, const book_t *book, const face_t *colors) {
    int i, y = 72;
    int step = book->count <= 6 ? 36 : 28;
    char line[96];
    center(16, "Phone Book", colors->title, colors->bg, 1);
    if(book->count < 1) {
        draw_text(32, 120, "No entries. Press N to add one.", colors->text, colors->bg);
    }
    for(i = ui->list_scroll; i < book->count && i < ui->list_scroll + 10; i++) {
        const pb_entry_t *entry = &book->entry[i];
        int on = i == ui->list_i;
        int fg = on ? colors->sel_fg : colors->text;
        int bg = on ? colors->sel_bg : colors->bg;
        if(on)
            draw_fill(0, y, DRAW_W, 16, bg);
        snprintf(line, sizeof(line), "%c %-24.24s",
                 i == book->def_index ? '*' : ' ', entry->name);
        draw_text(8, y, line, fg, bg);
        snprintf(line, sizeof(line), "%s:%u", entry->host, entry->port);
        draw_text(248, y, line, fg, bg);
        y += step;
    }
    if(ui->list_i >= 0 && ui->list_i < book->count && book->entry[ui->list_i].note[0])
        draw_text(32, 360, book->entry[ui->list_i].note, colors->dim, colors->bg);
    if(ui->confirm == 2)
        center(400, "Restore the built-in boards?  A yes    B no", colors->warn, colors->bg, 1);
    else if(ui->confirm)
        center(400, "Delete this entry?  A yes    B no", colors->warn, colors->bg, 1);
    else if(ui->status[0])
        center(400, ui->status, colors->warn, colors->bg, 1);
    footer(colors, "A Call  X Edit  Y Del  N New  B boards  R restore  Start default");
}

static void draw_field(int y, const char *label, const char *value, int cursor,
                       int active, const face_t *colors) {
    char shown[80];
    int len = (int)strlen(value);
    draw_text(32, y, label, colors->dim, colors->bg);
    snprintf(shown, sizeof(shown), "%s", value);
    if(active) {
        if(cursor < 0)
            cursor = 0;
        if(cursor > len)
            cursor = len;
        if(cursor < (int)sizeof(shown) - 1) {
            memmove(shown + cursor + 1, shown + cursor, strlen(shown + cursor) + 1);
            shown[cursor] = '_';
        }
    }
    draw_text(176, y, shown, active ? colors->accent : colors->text, colors->bg);
}

static void draw_edit(const ui_t *ui, const face_t *colors) {
    center(16, ui->editing_new ? "New entry" : "Edit entry", colors->title, colors->bg, 1);
    draw_field(80, "Name", ui->name, ui->cursor, ui->field == 0, colors);
    draw_field(124, "Host", ui->host, ui->cursor, ui->field == 1, colors);
    draw_field(168, "Port", ui->port, ui->cursor, ui->field == 2, colors);
    draw_field(212, "Note", ui->note, ui->cursor, ui->field == 3, colors);
    if(ui->status[0])
        draw_text(32, 280, ui->status, colors->warn, colors->bg);
    footer(colors, "Type the field. Enter saves. Esc or B cancels.");
}

static void setting_row(int y, const char *label, const char *value, int on,
                        const face_t *colors) {
    draw_text(48, y, label, on ? colors->sel_fg : colors->text,
              on ? colors->sel_bg : colors->bg);
    draw_text(320, y, value, on ? colors->accent : colors->dim, colors->bg);
}

static void draw_settings(const ui_t *ui, const book_t *book, const face_t *colors) {
    int i, y = 72;
    center(16, "Settings", colors->title, colors->bg, 1);
    for(i = 0; i < set_count(); i++) {
        int on = ui->field == i;
        switch(set_id(i)) {
            case SET_COLOR:
                setting_row(y, "Color", book_scheme_name(book->scheme), on, colors);
                break;
            case SET_ECHO:
                setting_row(y, "Local echo", book->local_echo ? "On" : "Off", on, colors);
                break;
            case SET_BACKSPACE:
                setting_row(y, "Backspace", book_backspace_name(book->backspace_is_del),
                            on, colors);
                break;
            case SET_QUIET:
                setting_row(y, "On connect", book_quiet_name(book->quiet), on, colors);
                break;
            case SET_SOUND:
                setting_row(y, "Sound", book->sound ? "On" : "Off", on, colors);
                break;
#ifdef DREAMTELNET_MODEM
            case SET_NETWORK:
                setting_row(y, "Network", book_net_name(book->net_pref), on, colors);
                break;
#endif
            default:
                break;
        }
        y += 40;
    }
    draw_text(48, 360, "Left and Right change a setting.", colors->dim, colors->bg);
    draw_text(48, 384, "You can type a host name or an IP address.", colors->dim, colors->bg);
    footer(colors, "Up Down move    Left Right change    B Back");
}

static void draw_about(const face_t *colors) {
    char line[64];
    center(48, "DreamTelnet BBS", colors->title, colors->bg, 2);
    snprintf(line, sizeof(line), "v%s", APP_VERSION);
    center(96, line, colors->accent, colors->bg, 1);
    center(160, "DreamTelnet BBS by Craig Kohler", colors->text, colors->bg, 1);
    center(200, "Based on Dreamcast IRC by Rich Stokes", colors->text, colors->bg, 1);
    center(256, "Built with KallistiOS", colors->text, colors->bg, 1);
    center(292, "KallistiOS uses its own BSD-like license.", colors->dim, colors->bg, 1);
    center(328, "This program is MIT licensed.", colors->dim, colors->bg, 1);
    footer(colors, "B or Esc returns");
}

static void draw_help(const book_t *book, const face_t *colors) {
    draw_fill(40, 70, 560, 340, colors->bg == 0 ? 1 : 0);
    draw_text(64, 88, "Help", colors->title, colors->bg == 0 ? 1 : 0);
    draw_text(64, 124, "Letters and numbers are sent as you press them.", colors->text, colors->bg == 0 ? 1 : 0);
    draw_text(64, 152, "Enter sends a return. Arrows send direction keys.", colors->text, colors->bg == 0 ? 1 : 0);
    draw_text(64, 180, book->backspace_is_del ?
              "Backspace sends Delete." : "Backspace sends Backspace.",
              colors->text, colors->bg == 0 ? 1 : 0);
    draw_text(64, 208, book->local_echo ? "Local echo is on." : "Local echo is off.",
              colors->text, colors->bg == 0 ? 1 : 0);
    draw_text(64, 236, "F1 to F10 send function keys. L and R scroll.", colors->text, colors->bg == 0 ? 1 : 0);
    draw_text(64, 264, "Y opens the on-screen keyboard if you have no keyboard.", colors->text, colors->bg == 0 ? 1 : 0);
    draw_text(64, 308, "H or A hangs up.  F12, B, or Esc closes help.", colors->accent, colors->bg == 0 ? 1 : 0);
}

void ui_draw(const ui_t *ui, const book_t *book, const char *call_name, int blink_on) {
    const face_t *colors = face(book);
    (void)blink_on;
    (void)call_name;
    draw_clear();
    if(ui->screen == SCR_TITLE)
        draw_title(ui, book, colors);
    else if(ui->screen == SCR_BOOK)
        draw_book(ui, book, colors);
    else if(ui->screen == SCR_EDIT)
        draw_edit(ui, colors);
    else if(ui->screen == SCR_SETTINGS)
        draw_settings(ui, book, colors);
    else if(ui->screen == SCR_ABOUT)
        draw_about(colors);
    if(ui->screen != SCR_CALL && ui->status[0] && ui->screen == SCR_TITLE)
        draw_text(16, 400, ui->status, colors->warn, colors->bg);
}

void ui_draw_help(const book_t *book) {
    draw_help(book, face(book));
}
