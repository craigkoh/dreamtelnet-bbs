#ifndef DC_BBS_FONT_CP437_H
#define DC_BBS_FONT_CP437_H

#include <stdint.h>

/* 256 CP437 glyphs, 16 rows, bit 7 is the leftmost pixel. */
extern const uint8_t font_cp437[256][16];

#endif
