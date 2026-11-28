#include "panel.h"
enum { W=375,H=320,TILE=8 };
void panel_rotate(uint32_t *dst,unsigned stride,const uint32_t *src){
 /* Small tiles reuse source cache lines instead of repeatedly walking
  * the entire source framebuffer in column order. */
 for(unsigned x0=0;x0<W;x0+=TILE)for(unsigned y0=0;y0<H;y0+=TILE){
  unsigned xe=x0+TILE<W?x0+TILE:W,ye=y0+TILE<H?y0+TILE:H;
  for(unsigned x=x0;x<xe;x++){
   uint32_t *out=dst+x*stride+H-1-y0;
   const uint32_t *in=src+y0*W+x;
   for(unsigned y=y0;y<ye;y++){*out=*in|0xff000000u;if(y+1<ye){out--;in+=W;}}
  }
 }
}
