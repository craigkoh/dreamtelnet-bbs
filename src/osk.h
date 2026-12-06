#ifndef DREAMTELNET_OSK_H
#define DREAMTELNET_OSK_H

#include "input.h"

/* On-screen keyboard for a controller with no hardware keyboard.
   The layout follows Rich Stokes' MIT osk.c (dreamcast-homebrew 09a8f9a);
   this file is a new implementation of that idea. */

enum {
    OSK_NONE = 0,
    OSK_USED,
    OSK_CHAR,
    OSK_ENTER,
    OSK_BACKSPACE,
    OSK_CLOSE
};

typedef struct osk {
    int open;
    int row;
    int col;
    int shift;
} osk_t;

void osk_init(osk_t *osk);
/* Returns OSK_NONE when the event was not used. byte is set for OSK_CHAR. */
int osk_handle(osk_t *osk, const input_event_t *event, unsigned char *byte);
void osk_draw(const osk_t *osk);

#endif
