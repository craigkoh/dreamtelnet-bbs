#include "telnet.h"

#include <string.h>

enum {
    TN_DATA = 0,
    TN_IAC,
    TN_WILL,
    TN_WONT,
    TN_DO,
    TN_DONT,
    TN_SB,
    TN_SB_IAC
};

enum {
    IAC = 255,
    DONT = 254,
    DO = 253,
    WONT = 252,
    WILL = 251,
    SB = 250,
    SE = 240,
    OPT_BINARY = 0,
    OPT_ECHO = 1,
    OPT_SGA = 3,
    OPT_TTYPE = 24,
    OPT_NAWS = 31
};

static int bit_get(const uint8_t *bits, int opt) {
    if(opt < 0 || opt > 255)
        return 0;
    return (bits[opt >> 3] >> (opt & 7)) & 1;
}

static void bit_set(uint8_t *bits, int opt, int on) {
    if(opt < 0 || opt > 255)
        return;
    if(on)
        bits[opt >> 3] |= (uint8_t)(1u << (opt & 7));
    else
        bits[opt >> 3] &= (uint8_t)~(1u << (opt & 7));
}

static void queue(telnet_t *tn, const uint8_t *data, int length) {
    if(tn->tx_len + length > (int)sizeof(tn->tx))
        return;
    memcpy(tn->tx + tn->tx_len, data, (size_t)length);
    tn->tx_len += length;
}

static void reply3(telnet_t *tn, uint8_t verb, uint8_t opt) {
    uint8_t seq[3] = {IAC, verb, opt};
    queue(tn, seq, 3);
}

static int we_will(int opt) {
    return opt == OPT_BINARY || opt == OPT_SGA || opt == OPT_TTYPE || opt == OPT_NAWS;
}

static int they_will(int opt) {
    return opt == OPT_BINARY || opt == OPT_ECHO || opt == OPT_SGA;
}

static void send_naws(telnet_t *tn) {
    uint8_t seq[9] = {IAC, SB, OPT_NAWS, 0, 80, 0, 25, IAC, SE};
    queue(tn, seq, 9);
}

static void send_ttype(telnet_t *tn) {
    uint8_t seq[10] = {IAC, SB, OPT_TTYPE, 0, 'A', 'N', 'S', 'I', IAC, SE};
    queue(tn, seq, 10);
}

static void on_will(telnet_t *tn, int opt) {
    int accept = they_will(opt);
    if(bit_get(tn->him_ans, opt) && bit_get(tn->him, opt) == accept)
        return;
    bit_set(tn->him_ans, opt, 1);
    bit_set(tn->him, opt, accept);
    reply3(tn, accept ? DO : DONT, (uint8_t)opt);
}

static void on_wont(telnet_t *tn, int opt) {
    if(bit_get(tn->him_ans, opt) && !bit_get(tn->him, opt))
        return;
    bit_set(tn->him_ans, opt, 1);
    bit_set(tn->him, opt, 0);
    reply3(tn, DONT, (uint8_t)opt);
}

static void on_do(telnet_t *tn, int opt) {
    int accept = we_will(opt);
    if(bit_get(tn->us_ans, opt) && bit_get(tn->us, opt) == accept)
        return;
    bit_set(tn->us_ans, opt, 1);
    bit_set(tn->us, opt, accept);
    reply3(tn, accept ? WILL : WONT, (uint8_t)opt);
    if(accept && opt == OPT_NAWS)
        send_naws(tn);
}

static void on_dont(telnet_t *tn, int opt) {
    if(bit_get(tn->us_ans, opt) && !bit_get(tn->us, opt))
        return;
    bit_set(tn->us_ans, opt, 1);
    bit_set(tn->us, opt, 0);
    reply3(tn, WONT, (uint8_t)opt);
}

static void sb_done(telnet_t *tn) {
    if(tn->sb_opt == OPT_TTYPE && tn->sb_len >= 1 && tn->sb[0] == 1)
        send_ttype(tn);
    tn->sb_len = 0;
}

static int emit(uint8_t *out, int filled, size_t capacity, uint8_t byte) {
    if((size_t)filled >= capacity)
        return filled;
    out[filled] = byte;
    return filled + 1;
}

void telnet_init(telnet_t *tn) {
    memset(tn, 0, sizeof(*tn));
}

int telnet_filter(telnet_t *tn, const uint8_t *data, size_t length,
                  uint8_t *out, size_t capacity) {
    size_t i;
    int filled = 0;

    for(i = 0; i < length; i++) {
        uint8_t byte = data[i];
        switch(tn->state) {
            case TN_DATA:
                if(byte == IAC)
                    tn->state = TN_IAC;
                else
                    filled = emit(out, filled, capacity, byte);
                break;
            case TN_IAC:
                if(byte == IAC) {
                    filled = emit(out, filled, capacity, IAC);
                    tn->state = TN_DATA;
                }
                else if(byte == WILL)
                    tn->state = TN_WILL;
                else if(byte == WONT)
                    tn->state = TN_WONT;
                else if(byte == DO)
                    tn->state = TN_DO;
                else if(byte == DONT)
                    tn->state = TN_DONT;
                else if(byte == SB) {
                    tn->sb_have = 0;
                    tn->sb_len = 0;
                    tn->sb_opt = 0;
                    tn->state = TN_SB;
                }
                else
                    tn->state = TN_DATA;
                break;
            case TN_WILL:
                on_will(tn, byte);
                tn->state = TN_DATA;
                break;
            case TN_WONT:
                on_wont(tn, byte);
                tn->state = TN_DATA;
                break;
            case TN_DO:
                on_do(tn, byte);
                tn->state = TN_DATA;
                break;
            case TN_DONT:
                on_dont(tn, byte);
                tn->state = TN_DATA;
                break;
            case TN_SB:
                if(!tn->sb_have) {
                    tn->sb_opt = byte;
                    tn->sb_have = 1;
                    tn->sb_len = 0;
                    break;
                }
                if(byte == IAC)
                    tn->state = TN_SB_IAC;
                else if(tn->sb_len < (int)sizeof(tn->sb))
                    tn->sb[tn->sb_len++] = byte;
                break;
            case TN_SB_IAC:
                if(byte == SE) {
                    sb_done(tn);
                    tn->state = TN_DATA;
                }
                else if(byte == IAC) {
                    if(tn->sb_len < (int)sizeof(tn->sb))
                        tn->sb[tn->sb_len++] = IAC;
                    tn->state = TN_SB;
                }
                else {
                    tn->state = TN_DATA;
                }
                break;
            default:
                tn->state = TN_DATA;
                break;
        }
    }
    return filled;
}

int telnet_take_tx(telnet_t *tn, uint8_t *dest, size_t capacity) {
    int length = tn->tx_len;
    if(length <= 0)
        return 0;
    if((size_t)length > capacity)
        length = (int)capacity;
    memcpy(dest, tn->tx, (size_t)length);
    if(length < tn->tx_len)
        memmove(tn->tx, tn->tx + length, (size_t)(tn->tx_len - length));
    tn->tx_len -= length;
    return length;
}

int telnet_escape(const uint8_t *data, size_t length, uint8_t *dest, size_t capacity) {
    size_t i;
    int filled = 0;
    for(i = 0; i < length; i++) {
        if((size_t)filled >= capacity)
            break;
        dest[filled++] = data[i];
        if(data[i] == IAC) {
            if((size_t)filled >= capacity)
                break;
            dest[filled++] = IAC;
        }
    }
    return filled;
}
