#include "session.h"

#include <string.h>

static const uint8_t POKE[3] = {0xff, 0xfc, 0x63};
static const char *const GARBAGE[] = {"AT+NET1", "ATH0S0"};
static const char *const BUSY[] = {"line is busy", "line is resetting"};

static void queue_extra(session_t *session, const uint8_t *data, int length) {
    if(session->extra_len + length > (int)sizeof(session->extra_tx))
        return;
    memcpy(session->extra_tx + session->extra_len, data, (size_t)length);
    session->extra_len += length;
}

static void scan_policy(session_t *session, const uint8_t *data, size_t length) {
    size_t i, g, b;

    for(i = 0; i < length; i++) {
        unsigned char byte = data[i];
        if(byte < 32 || byte >= 127)
            continue;
        if(session->printable_len >= (int)sizeof(session->printable) - 1) {
            memmove(session->printable, session->printable + 16,
                    sizeof(session->printable) - 16);
            session->printable_len -= 16;
        }
        session->printable[session->printable_len++] = (char)byte;
        session->printable[session->printable_len] = '\0';
        for(g = 0; g < sizeof(GARBAGE) / sizeof(GARBAGE[0]); g++) {
            if(strstr(session->printable, GARBAGE[g]))
                session->garbage = 1;
        }
        for(b = 0; b < sizeof(BUSY) / sizeof(BUSY[0]); b++) {
            if(strstr(session->printable, BUSY[b]))
                session->busy = 1;
        }
    }
}

static void remember_tail(session_t *session, const uint8_t *data, size_t length) {
    uint8_t combined[24];
    size_t total = (size_t)session->tail_len + length;
    size_t keep;
    const uint8_t *src;

    if(total > sizeof(combined)) {
        /* Only the join between packets can split a short token. */
        size_t take_new = length > 16 ? 16 : length;
        memcpy(combined, session->tail, (size_t)session->tail_len);
        memcpy(combined + session->tail_len, data + length - take_new, take_new);
        total = (size_t)session->tail_len + take_new;
        src = combined;
    }
    else {
        memcpy(combined, session->tail, (size_t)session->tail_len);
        memcpy(combined + session->tail_len, data, length);
        src = combined;
    }
    keep = total > sizeof(session->tail) ? sizeof(session->tail) : total;
    memcpy(session->tail, src + total - keep, keep);
    session->tail_len = (int)keep;
}

static void feed_filtered(session_t *session, uint8_t byte) {
    if(session->stripping) {
        if(byte == POKE[session->strip_got]) {
            session->held[session->strip_got++] = byte;
            if(session->strip_got == 3) {
                session->stripping = 0;
                session->strip_got = 0;
            }
            return;
        }
        if(session->strip_got) {
            term_feed(&session->term, session->held, (size_t)session->strip_got);
            session->strip_got = 0;
        }
        session->stripping = 0;
    }
    term_feed(&session->term, &byte, 1);
}

void session_init(session_t *session, uint32_t now_ms, int quiet_ms, int quirks) {
    memset(session, 0, sizeof(*session));
    term_init(&session->term);
    telnet_init(&session->telnet);
    session->connected_ms = now_ms;
    session->last_rx_ms = now_ms;
    session->quiet_ms = quiet_ms;
    session->quirks = quirks ? 1 : 0;
}

void session_rx(session_t *session, const uint8_t *data, size_t length, uint32_t now_ms) {
    size_t i;
    uint8_t plain[1024];
    int plain_len;
    if(!length)
        return;
    if(session->quirks) {
        scan_policy(session, data, length);
        remember_tail(session, data, length);
    }
    session->last_rx_ms = now_ms;
    session->rx_bytes += (int)length;
    if(session->garbage)
        return;
    if(session->quirks) {
        for(i = 0; i < length; i++)
            feed_filtered(session, data[i]);
        return;
    }
    /* Telnet replies must not be treated as a keepalive. IAC NOP is never queued. */
    plain_len = 0;
    for(i = 0; i < length; ) {
        size_t chunk = length - i;
        if(chunk > sizeof(plain))
            chunk = sizeof(plain);
        plain_len = telnet_filter(&session->telnet, data + i, chunk, plain, sizeof(plain));
        if(plain_len > 0)
            term_feed(&session->term, plain, (size_t)plain_len);
        i += chunk;
    }
}

void session_poll(session_t *session, uint32_t now_ms) {
    int stalled;
    /* The logo arrives in small chunks. Hold an EMSI prefix across those
       chunks, but not across a quiet prompt or a '*' would stay invisible. */
    /* Hold a split EMSI prefix or a split UTF-8 lead across chunks, but
       not across a quiet prompt, or a real character would stay invisible. */
    if((uint32_t)(now_ms - session->last_rx_ms) >= 80)
        term_release_hold(&session->term);
    if(!session->quirks || session->poked || session->garbage || session->user_sent)
        return;
    if(session->rx_bytes == 0) {
        if((uint32_t)(now_ms - session->connected_ms) >= SESSION_POKE_EMPTY_MS) {
            queue_extra(session, POKE, 3);
            session->poked = 1;
            session->stripping = 1;
            session->strip_got = 0;
        }
        return;
    }
    stalled = (uint32_t)(now_ms - session->last_rx_ms) >= SESSION_POKE_STALL_MS;
    if(stalled && session->rx_bytes < SESSION_POKE_STALL_MAX &&
       (uint32_t)(now_ms - session->connected_ms) >= SESSION_SETTLE_MS) {
        queue_extra(session, POKE, 3);
        session->poked = 1;
        session->stripping = 1;
        session->strip_got = 0;
    }
}

int session_take_tx(session_t *session, uint8_t *dest, size_t capacity) {
    int filled = term_take_tx(&session->term, dest, capacity);
    int room, take;
    if(filled < 0)
        filled = 0;
    room = (int)capacity - filled;
    if(room > 0 && !session->quirks) {
        take = telnet_take_tx(&session->telnet, dest + filled, (size_t)room);
        filled += take;
        room -= take;
    }
    if(room <= 0 || session->extra_len <= 0)
        return filled;
    take = session->extra_len < room ? session->extra_len : room;
    memcpy(dest + filled, session->extra_tx, (size_t)take);
    if(take < session->extra_len)
        memmove(session->extra_tx, session->extra_tx + take, (size_t)(session->extra_len - take));
    session->extra_len -= take;
    return filled + take;
}

void session_note_user(session_t *session) {
    session->user_sent = 1;
}

int session_keys_open(const session_t *session, uint32_t now_ms) {
    if(session->garbage)
        return 0;
    if(session->rx_bytes > 0)
        return 1;
    if(session->quiet_ms < 0)
        return 1;
    if(session->quiet_ms > 0 &&
       (uint32_t)(now_ms - session->connected_ms) >= (uint32_t)session->quiet_ms)
        return 1;
    return 0;
}

int session_garbage(const session_t *session) {
    return session->garbage;
}

int session_busy(const session_t *session) {
    return session->busy;
}
