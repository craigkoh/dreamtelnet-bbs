#ifndef DC_BBS_INPUT_H
#define DC_BBS_INPUT_H

/* Raw key events. HID codes are never treated as ASCII: Up is 0x52, which
   is also 'R'. Delete is reported separately from Backspace so the session
   can send 0x7F. F1 to F10 use INPUT_FKEY with byte 1..10. */

enum {
    INPUT_NONE = 0,
    INPUT_CHAR,
    INPUT_ENTER,
    INPUT_BACKSPACE,
    INPUT_DELETE,
    INPUT_TAB,
    INPUT_LEFT,
    INPUT_RIGHT,
    INPUT_UP,
    INPUT_DOWN,
    INPUT_PGUP,
    INPUT_PGDN,
    INPUT_HOME,
    INPUT_END,
    INPUT_ESC,
    INPUT_MENU,
    INPUT_CONNECT,
    INPUT_QUIT,
    INPUT_BACK,
    INPUT_X,
    INPUT_Y,
    INPUT_FKEY,
    INPUT_LTRIG,
    INPUT_RTRIG
};

typedef struct input_event {
    int kind;
    unsigned char byte;
} input_event_t;

int input_poll(input_event_t *out, int max_events);
int input_keyboard_connected(void);

#endif
