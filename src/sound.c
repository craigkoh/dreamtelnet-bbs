#include "sound.h"

#include <dc/sound/sfxmgr.h>
#include <dc/sound/sound.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Original tones, generated here from a sine table. Nothing in this file is
   sampled from a modem, a game, or Sega. */

#define RATE 22050

static const int16_t SINE[256] = {
         0,    804,   1608,   2410,   3212,   4011,   4808,   5602,
      6393,   7179,   7962,   8739,   9512,  10278,  11039,  11793,
     12539,  13279,  14010,  14732,  15446,  16151,  16846,  17530,
     18204,  18868,  19519,  20159,  20787,  21403,  22005,  22594,
     23170,  23731,  24279,  24811,  25329,  25832,  26319,  26790,
     27245,  27683,  28105,  28510,  28898,  29268,  29621,  29956,
     30273,  30571,  30852,  31113,  31356,  31580,  31785,  31971,
     32137,  32285,  32412,  32521,  32609,  32678,  32728,  32757,
     32767,  32757,  32728,  32678,  32609,  32521,  32412,  32285,
     32137,  31971,  31785,  31580,  31356,  31113,  30852,  30571,
     30273,  29956,  29621,  29268,  28898,  28510,  28105,  27683,
     27245,  26790,  26319,  25832,  25329,  24811,  24279,  23731,
     23170,  22594,  22005,  21403,  20787,  20159,  19519,  18868,
     18204,  17530,  16846,  16151,  15446,  14732,  14010,  13279,
     12539,  11793,  11039,  10278,   9512,   8739,   7962,   7179,
      6393,   5602,   4808,   4011,   3212,   2410,   1608,    804,
         0,   -804,  -1608,  -2410,  -3212,  -4011,  -4808,  -5602,
     -6393,  -7179,  -7962,  -8739,  -9512, -10278, -11039, -11793,
    -12539, -13279, -14010, -14732, -15446, -16151, -16846, -17530,
    -18204, -18868, -19519, -20159, -20787, -21403, -22005, -22594,
    -23170, -23731, -24279, -24811, -25329, -25832, -26319, -26790,
    -27245, -27683, -28105, -28510, -28898, -29268, -29621, -29956,
    -30273, -30571, -30852, -31113, -31356, -31580, -31785, -31971,
    -32137, -32285, -32412, -32521, -32609, -32678, -32728, -32757,
    -32767, -32757, -32728, -32678, -32609, -32521, -32412, -32285,
    -32137, -31971, -31785, -31580, -31356, -31113, -30852, -30571,
    -30273, -29956, -29621, -29268, -28898, -28510, -28105, -27683,
    -27245, -26790, -26319, -25832, -25329, -24811, -24279, -23731,
    -23170, -22594, -22005, -21403, -20787, -20159, -19519, -18868,
    -18204, -17530, -16846, -16151, -15446, -14732, -14010, -13279,
    -12539, -11793, -11039, -10278,  -9512,  -8739,  -7962,  -7179,
     -6393,  -5602,  -4808,  -4011,  -3212,  -2410,  -1608,   -804
};

static int ready;
static sfxhnd_t chime_hnd = SFXHND_INVALID;
static sfxhnd_t dial_hnd = SFXHND_INVALID;

static int samples_for(int ms) {
    int n = ms * RATE / 1000;
    return (n + 15) & ~15;
}

static void mix(int16_t *pcm, int total, int start, int dur, int freq, int amp) {
    uint32_t step = (uint32_t)(((uint64_t)freq << 16) / RATE);
    uint32_t phase = 0;
    int i;

    if(start < 0 || amp <= 0 || dur <= 0)
        return;
    if(start >= total)
        return;
    if(start + dur > total)
        dur = total - start;
    for(i = 0; i < dur; i++) {
        int env = 255;
        int sample, mixed;
        if(i < 48)
            env = i * 255 / 48;
        else if(dur > 96 && i > dur - 96)
            env = (dur - i) * 255 / 96;
        sample = (int)SINE[(phase >> 8) & 255] * amp / 32767;
        sample = sample * env / 255;
        mixed = pcm[start + i] + sample;
        if(mixed > 32767)
            mixed = 32767;
        if(mixed < -32768)
            mixed = -32768;
        pcm[start + i] = (int16_t)mixed;
        phase += step;
    }
}

static int at(int ms) {
    return ms * RATE / 1000;
}

static sfxhnd_t load_pcm(int16_t *pcm, int samples) {
    sfxhnd_t handle;
    size_t bytes = (size_t)samples * sizeof(int16_t);
    handle = snd_sfx_load_raw_buf((char *)pcm, bytes, RATE, 16, 1);
    free(pcm);
    return handle;
}

static int16_t *silence(int samples) {
    return calloc((size_t)samples, sizeof(int16_t));
}

static void build_chime(void) {
    int n = samples_for(760);
    int16_t *pcm = silence(n);
    if(!pcm)
        return;
    /* F4, A4, D5. A short chord, not a borrowed melody. */
    mix(pcm, n, at(0), at(160), 349, 15000);
    mix(pcm, n, at(200), at(160), 440, 15000);
    mix(pcm, n, at(400), at(320), 587, 14000);
    chime_hnd = load_pcm(pcm, n);
}

static void build_dial(void) {
    int n = samples_for(1600);
    int16_t *pcm = silence(n);
    int t, on;
    if(!pcm)
        return;
    /* Dial tone, three beeps, then an alternating handshake. */
    mix(pcm, n, at(0), at(280), 350, 8000);
    mix(pcm, n, at(0), at(280), 440, 8000);
    mix(pcm, n, at(380), at(90), 620, 14000);
    mix(pcm, n, at(540), at(90), 480, 14000);
    mix(pcm, n, at(700), at(140), 620, 14000);
    on = 0;
    for(t = at(920); t < at(1500); t += at(36)) {
        mix(pcm, n, t, at(36), on ? 2100 : 1250, 9000);
        on = !on;
    }
    dial_hnd = load_pcm(pcm, n);
}

void sound_init(void) {
    if(snd_init() < 0) {
        printf("dreamtelnet: sound unavailable\n");
        return;
    }
    build_chime();
    build_dial();
    ready = chime_hnd != SFXHND_INVALID || dial_hnd != SFXHND_INVALID;
    if(!ready)
        printf("dreamtelnet: sound unavailable\n");
}

void sound_chime(void) {
    if(ready && chime_hnd != SFXHND_INVALID)
        snd_sfx_play(chime_hnd, 200, 128);
}

void sound_dial(void) {
    if(ready && dial_hnd != SFXHND_INVALID)
        snd_sfx_play(dial_hnd, 190, 128);
}

void sound_stop(void) {
    if(ready)
        snd_sfx_stop_all();
}
