#ifndef DC_GEM_ATLAS_H
#define DC_GEM_ATLAS_H
#include <stdint.h>
enum { GEM_PIXELS=28*28, GEM_COUNT=7 };
int gem_atlas_load(const char *,uint32_t [GEM_COUNT][GEM_PIXELS]);
uint32_t gem_atlas_blend(uint32_t dst,uint32_t src);
#endif
