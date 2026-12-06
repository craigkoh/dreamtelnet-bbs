#ifndef DREAMTELNET_VMU_BANNER_H
#define DREAMTELNET_VMU_BANNER_H

/* Draw a short board name on the controller VMU LCD. Names that do not
   fit in 12 columns, or that use a character this tiny font cannot draw,
   leave the LCD unchanged. vmu_banner_clear blanks it. */
void vmu_banner_show(const char *name);
void vmu_banner_clear(void);

#endif
