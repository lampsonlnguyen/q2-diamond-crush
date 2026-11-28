#ifndef DC_PANEL_H
#define DC_PANEL_H
#include <stdint.h>
/* Rotate the 375x320 XRGB landscape view into 320x375 portrait panel.
 * stride is in uint32_t pixels, and may include padding. */
void panel_rotate(uint32_t *dst,unsigned stride,const uint32_t *src);
#endif
