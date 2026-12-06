#ifndef DC_BBS_SESSION_H
#define DC_BBS_SESSION_H

#include "telnet.h"
#include "term.h"

#include <stddef.h>
#include <stdint.h>

/* Call policy, kept separate from the ANSI parser so the host can test it.

   One shipped board is a Remote Access system that sends no telnet options.
   For that entry only, quirks stays on: hang up if the text contains modem
   setup words, and send one IAC WONT 99 if the line stays empty for 12 s or
   stalls inside the first 40 bytes. IAC does not reset that board's idle
   timer, so this layer never sends IAC NOP. Every other entry speaks telnet
   and does not use those quirks. */

#define SESSION_SETTLE_MS 1500
#define SESSION_POKE_EMPTY_MS 12000
#define SESSION_POKE_STALL_MS 8000
#define SESSION_POKE_STALL_MAX 40

typedef struct session {
    term_t term;
    uint32_t connected_ms;
    uint32_t last_rx_ms;
    int rx_bytes;
    int poked;
    int user_sent;
    int garbage;
    int busy;
    int stripping;
    int strip_got;
    uint8_t held[3];
    uint8_t tail[8];
    int tail_len;
    char printable[48];
    int printable_len;
    uint8_t extra_tx[16];
    int extra_len;
    int quiet_ms;
    int quirks;
    telnet_t telnet;
} session_t;

/* quiet_ms: 0 waits until the other side speaks, negative lets you type
   immediately, and a positive value also opens the keyboard after that
   many milliseconds. quirks is nonzero only for the Remote Access entry. */
void session_init(session_t *session, uint32_t now_ms, int quiet_ms, int quirks);
void session_rx(session_t *session, const uint8_t *data, size_t length, uint32_t now_ms);
void session_poll(session_t *session, uint32_t now_ms);
int session_take_tx(session_t *session, uint8_t *dest, size_t capacity);
void session_note_user(session_t *session);
/* Nonzero once board bytes have arrived, so a key cannot land before
   the other side has spoken when the setting asks for that. */
int session_keys_open(const session_t *session, uint32_t now_ms);
int session_garbage(const session_t *session);
int session_busy(const session_t *session);

#endif
