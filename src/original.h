#ifndef DC_ORIGINAL_H
#define DC_ORIGINAL_H
#include "ro.h"
int original_load(const uint8_t *,unsigned);
void original_message(uint32_t *,int,int,unsigned,unsigned);
void original_number(uint32_t *,int,int,uint64_t,unsigned);
int original_ready(void);
void original_unload(void);
unsigned original_pixel_bytes(void);
#endif
