#ifndef DC_GEM_RENDER_H
#define DC_GEM_RENDER_H
#include <stdint.h>
#include "gem_atlas.h"
#include "board_layout.h"
/* One pre-scaled RGBA atlas; row bounds skip fully transparent edges. */
typedef struct {
 uint32_t pixel[GEM_COUNT][BOARD_GEM_SIZE*BOARD_GEM_SIZE];
 uint8_t first[GEM_COUNT][BOARD_GEM_SIZE],end[GEM_COUNT][BOARD_GEM_SIZE];
} GemRender;
void gem_render_init(GemRender *,const uint32_t [GEM_COUNT][GEM_PIXELS]);
void gem_render_draw(const GemRender *,uint32_t *,unsigned,int,int,int,int,int,int);
void gem_render_fade(const uint32_t *,uint32_t *,int,int,int,unsigned,int,int,int,int);
#endif
