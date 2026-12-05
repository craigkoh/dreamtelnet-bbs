#ifndef DC_BBS_SESSION_H
#define DC_BBS_SESSION_H

#include "term.h"

#include <stddef.h>
#include <stdint.h>

/* What the relay and the softmodem require of a caller, kept separate from
   the ANSI parser so it can be tested on the host.

   A live Guest call on 5 Dec 2026 saw the first byte at about 6.7 s, with
   no telnet negotiation, and the logo arrived in small chunks with no poke.
   Poking at 2.5 s would hit a healthy call before Remote Access answers, so
   the empty-line poke waits 12 s. IAC WONT does not reset RA's idle timer
   (warning around 3 minutes); this layer never sends a keepalive. */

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
    uint8_t extra_tx[8];
    int extra_len;
    int quiet_ms;
} session_t;

/* quiet_ms: 0 waits until the other side speaks, negative lets you type
   immediately, and a positive value also opens the keyboard after that
   many milliseconds. */
void session_init(session_t *session, uint32_t now_ms, int quiet_ms);
void session_rx(session_t *session, const uint8_t *data, size_t length, uint32_t now_ms);
void session_poll(session_t *session, uint32_t now_ms);
int session_take_tx(session_t *session, uint8_t *dest, size_t capacity);
void session_note_user(session_t *session);
/* Nonzero once board bytes have arrived, so a key cannot land in the
   relay's settle window or before Remote Access has answered. */
int session_keys_open(const session_t *session, uint32_t now_ms);
int session_garbage(const session_t *session);
int session_busy(const session_t *session);

#endif
