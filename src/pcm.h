#ifndef DC_PCM_H
#define DC_PCM_H
#include <stdint.h>
/* Frame samples use native S16 values; legacy unsigned mono is supported. */
void pcm_frame(const uint8_t *data,unsigned channels,unsigned frame,int *left,int *right);
#endif
