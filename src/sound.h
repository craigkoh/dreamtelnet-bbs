#ifndef DREAMTELNET_SOUND_H
#define DREAMTELNET_SOUND_H

/* Startup chime and connect tone. Both are synthesized in sound.c. */
void sound_init(void);
void sound_chime(void);
void sound_dial(void);
void sound_stop(void);

#endif
