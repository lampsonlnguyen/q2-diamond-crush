#ifndef DC_HUD_H
#define DC_HUD_H
#include <stdint.h>
/* HUD remains in the left column of the 375x320 landscape framebuffer. */
unsigned hud_meter_step(unsigned shown,unsigned target,unsigned ms);
enum { HUD_METER_X0=37, HUD_METER_Y0=121, HUD_METER_X1=60, HUD_METER_Y1=279 };
unsigned hud_meter_height(unsigned bonus);
void hud_meter_draw(uint32_t *dst,unsigned bonus,int warning);
void hud_frame(uint32_t *dst,unsigned bonus,int warning);
#endif
