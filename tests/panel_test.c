#include "panel.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>
enum { W=375,H=320,STRIDE=328 };
static uint32_t src[W*H],out[W*STRIDE],expected[W*STRIDE];
int main(void){
 for(unsigned i=0;i<W*H;i++)src[i]=(i*2654435761u)&0xffffffu;
 for(unsigned i=0;i<W*STRIDE;i++)out[i]=expected[i]=0x12345678;
 for(unsigned x=0;x<W;x++)for(unsigned y=0;y<H;y++)
  expected[x*STRIDE+H-1-y]=src[y*W+x]|0xff000000u;
 clock_t start=clock();
 for(unsigned i=0;i<100;i++)panel_rotate(out,STRIDE,src);
 for(unsigned i=0;i<W*STRIDE;i++)assert(out[i]==expected[i]);
 printf("Host rotated 100 frames in %.3f s (not Q2 timing)\n",(double)(clock()-start)/CLOCKS_PER_SEC);
 return 0;
}
