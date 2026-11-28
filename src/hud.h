#ifndef DC_HUD_H
#define DC_HUD_H
#include <stdint.h>
/* HUD remains in the left column of the 375x320 landscape framebuffer. */
unsigned hud_meter_step(unsigned shown,unsigned target,unsigned ms);
void hud_frame(uint32_t *dst,unsigned bonus,int warning);
#endif
