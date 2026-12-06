#include "input.h"

#include <dc/maple.h>
#include <dc/maple/controller.h>
#include <dc/maple/keyboard.h>
#include <kos.h>

static maple_device_t *keyboard;
static uint32_t previous_buttons;
static int previous_ltrig;
static int previous_rtrig;
static uint64_t repeat_at;
static int repeat_key;

static int push(input_event_t *out, int count, int max_events, int kind, unsigned char byte) {
    if(count >= max_events)
        return count;
    out[count].kind = kind;
    out[count].byte = byte;
    return count + 1;
}

static int kind_for_key(kbd_key_t key, kbd_mods_t mods, kbd_leds_t leds,
                        kbd_region_t region, unsigned char *byte) {
    *byte = 0;
    if((mods.raw & KBD_MOD_CTRL) && key == KBD_KEY_RBRACKET)
        return INPUT_MENU;
    if((mods.raw & KBD_MOD_CTRL) && key >= KBD_KEY_A && key <= KBD_KEY_Z) {
        *byte = (unsigned char)(1 + key - KBD_KEY_A);
        return INPUT_CHAR;
    }
    if(key == KBD_KEY_ENTER || key == KBD_KEY_PAD_ENTER)
        return INPUT_ENTER;
    if(key == KBD_KEY_BACKSPACE)
        return INPUT_BACKSPACE;
    if(key == KBD_KEY_DEL)
        return INPUT_DELETE;
    if(key == KBD_KEY_TAB)
        return INPUT_TAB;
    if(key == KBD_KEY_ESCAPE)
        return INPUT_ESC;
    if(key == KBD_KEY_F12)
        return INPUT_MENU;
    if(key >= KBD_KEY_F1 && key <= KBD_KEY_F10) {
        *byte = (unsigned char)(1 + key - KBD_KEY_F1);
        return INPUT_FKEY;
    }
    if(key == KBD_KEY_UP || key == KBD_KEY_DOWN ||
       key == KBD_KEY_LEFT || key == KBD_KEY_RIGHT) {
        *byte = 1; /* keyboard, not the controller d-pad */
        if(key == KBD_KEY_UP)
            return INPUT_UP;
        if(key == KBD_KEY_DOWN)
            return INPUT_DOWN;
        if(key == KBD_KEY_LEFT)
            return INPUT_LEFT;
        return INPUT_RIGHT;
    }
    if(key == KBD_KEY_PGUP)
        return INPUT_PGUP;
    if(key == KBD_KEY_PGDOWN)
        return INPUT_PGDN;
    if(key == KBD_KEY_HOME)
        return INPUT_HOME;
    if(key == KBD_KEY_END)
        return INPUT_END;
    *byte = (unsigned char)kbd_key_to_ascii(key, region, mods, leds);
    if(*byte >= 32 && *byte < 127)
        return INPUT_CHAR;
    return INPUT_NONE;
}

static int repeatable(int kind) {
    return kind == INPUT_BACKSPACE || kind == INPUT_DELETE ||
           kind == INPUT_LEFT || kind == INPUT_RIGHT ||
           kind == INPUT_UP || kind == INPUT_DOWN;
}

int input_keyboard_connected(void) {
    return keyboard && keyboard->valid;
}

int input_poll(input_event_t *out, int max_events) {
    int count = 0;
    uint64_t now = timer_ms_gettime64();
    maple_device_t *controller;
    uint32_t buttons = 0;
    uint32_t pressed;

    if(!keyboard || !keyboard->valid)
        keyboard = maple_enum_type(0, MAPLE_FUNC_KEYBOARD);

    if(keyboard && keyboard->valid) {
        kbd_state_t *state = kbd_get_state(keyboard);
        int event;
        while(count < max_events &&
              (event = kbd_queue_pop(keyboard, false)) != KBD_QUEUE_END) {
            kbd_key_t key = (kbd_key_t)(event & 0xff);
            kbd_mods_t mods;
            kbd_leds_t leds;
            unsigned char byte = 0;
            int kind;
            mods.raw = (uint8_t)((event >> 8) & 0xff);
            leds.raw = (uint8_t)((event >> 16) & 0xff);
            kind = kind_for_key(key, mods, leds,
                                state ? state->region : KBD_REGION_US, &byte);
            if(kind == INPUT_NONE)
                continue;
            count = push(out, count, max_events, kind, byte);
            if(repeatable(kind)) {
                repeat_key = key;
                repeat_at = now + 420;
            }
            else {
                repeat_key = 0;
            }
        }
        if(state && repeat_key && count < max_events) {
            if(state->key_states[repeat_key].is_down && now >= repeat_at) {
                kbd_mods_t mods = state->cond.modifiers;
                kbd_leds_t leds = state->cond.leds;
                unsigned char byte = 0;
                int kind = kind_for_key((kbd_key_t)repeat_key, mods, leds,
                                        state->region, &byte);
                if(kind != INPUT_NONE)
                    count = push(out, count, max_events, kind, byte);
                repeat_at = now + 70;
            }
            else if(!state->key_states[repeat_key].is_down) {
                repeat_key = 0;
            }
        }
    }

    controller = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
    {
        cont_state_t *pad = NULL;
        if(controller && controller->valid)
            pad = (cont_state_t *)maple_dev_status(controller);
        if(pad)
            buttons = pad->buttons;
        pressed = buttons & ~previous_buttons;
        previous_buttons = buttons;
        if(pressed & CONT_START)
            count = push(out, count, max_events, INPUT_QUIT, 0);
        if(pressed & CONT_A)
            count = push(out, count, max_events, INPUT_CONNECT, 0);
        if(pressed & CONT_B)
            count = push(out, count, max_events, INPUT_BACK, 0);
        if(pressed & CONT_X)
            count = push(out, count, max_events, INPUT_X, 0);
        if(pressed & CONT_Y)
            count = push(out, count, max_events, INPUT_Y, 0);
        if(pressed & CONT_DPAD_UP)
            count = push(out, count, max_events, INPUT_UP, 0);
        if(pressed & CONT_DPAD_DOWN)
            count = push(out, count, max_events, INPUT_DOWN, 0);
        if(pressed & CONT_DPAD_LEFT)
            count = push(out, count, max_events, INPUT_LEFT, 0);
        if(pressed & CONT_DPAD_RIGHT)
            count = push(out, count, max_events, INPUT_RIGHT, 0);
        if(pad) {
            int ltrig = pad->ltrig > 200;
            int rtrig = pad->rtrig > 200;
            if(ltrig && !previous_ltrig)
                count = push(out, count, max_events, INPUT_LTRIG, 0);
            if(rtrig && !previous_rtrig)
                count = push(out, count, max_events, INPUT_RTRIG, 0);
            previous_ltrig = ltrig;
            previous_rtrig = rtrig;
        }
        else {
            previous_ltrig = 0;
            previous_rtrig = 0;
        }
    }
    return count;
}
