#ifndef DC_BBS_TELNET_H
#define DC_BBS_TELNET_H

#include <stddef.h>
#include <stdint.h>

/* Passive RFC 854 parser. It answers only options the server asks about,
   and it never sends IAC NOP. A compatibility entry does not use this. */

typedef struct telnet {
    int state;
    int sb_opt;
    int sb_have;
    int sb_len;
    uint8_t sb[16];
    uint8_t us[32];
    uint8_t him[32];
    uint8_t us_ans[32];
    uint8_t him_ans[32];
    uint8_t tx[96];
    int tx_len;
} telnet_t;

void telnet_init(telnet_t *tn);
/* Copy displayable bytes into out. Replies stay queued on tn. */
int telnet_filter(telnet_t *tn, const uint8_t *data, size_t length,
                  uint8_t *out, size_t capacity);
int telnet_take_tx(telnet_t *tn, uint8_t *dest, size_t capacity);
/* Double a literal 0xFF so it is not read as IAC. Returns bytes written. */
int telnet_escape(const uint8_t *data, size_t length, uint8_t *dest, size_t capacity);

#endif
