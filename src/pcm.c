#include "pcm.h"
static int s16(const uint8_t *p){
 unsigned u=p[0]|((unsigned)p[1]<<8);return u>=32768?(int)u-65536:(int)u;
}
void pcm_frame(const uint8_t *data,unsigned channels,unsigned frame,int *left,int *right){
 if(!channels){*left=*right=((int)data[frame]-128)*256;return;}
 const uint8_t *p=data+frame*channels*2;
 *left=s16(p);*right=channels==2?s16(p+2):*left;
}
