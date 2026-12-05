#ifndef DREAMTELNET_UI_H
#define DREAMTELNET_UI_H

#include "input.h"
#include "phonebook.h"

#define APP_NAME "DreamTelnet BBS"

enum {
    SCR_TITLE = 0,
    SCR_BOOK,
    SCR_EDIT,
    SCR_SETTINGS,
    SCR_ABOUT,
    SCR_CALL
};

enum { UI_NONE = 0, UI_CALL, UI_HANGUP, UI_QUIT };

typedef struct ui {
    int screen;
    int menu;
    int list_i;
    int list_scroll;
    int field;
    int cursor;
    int editing_index;
    int editing_new;
    int confirm;
    int help;
    int dirty;
    int call_index;
    char name[28];
    char host[60];
    char port[8];
    char note[36];
    char status[96];
} ui_t;

void ui_init(ui_t *ui);
int ui_handle(ui_t *ui, book_t *book, const input_event_t *event);
void ui_draw(const ui_t *ui, const book_t *book, const char *call_name, int blink_on);
void ui_draw_help(const book_t *book);
void ui_open_edit(ui_t *ui, const book_t *book, int index, int is_new);

#endif
