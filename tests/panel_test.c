#include "panel.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>
#include <string.h>
enum { W=375,H=320,STRIDE=328 };
static uint32_t src[W*H],out[W*STRIDE],expected[W*STRIDE];
static uint32_t pages[2][W*STRIDE];
static void verify_page(unsigned i){
 panel_rotate(expected,STRIDE,src);
 for(unsigned x=0;x<W;x++){
  assert(!memcmp(pages[i]+x*STRIDE,expected+x*STRIDE,H*4));
  for(unsigned y=H;y<STRIDE;y++)assert(pages[i][x*STRIDE+y]==0);
 }
}
static void update(PanelPages *state,PanelRect r){
 for(unsigned y=r.y0;y<r.y1;y++)for(unsigned x=r.x0;x<r.x1;x++)src[y*W+x]^=0x123456u;
 unsigned back=state->front^1;
 PanelRect damage=panel_pages_prepare(state,r);
 panel_rotate_region(pages[back],STRIDE,src,damage);
 panel_pages_commit(state);
 assert(state->front==back);
 verify_page(back);
}
int main(void){
 for(unsigned i=0;i<W*H;i++)src[i]=(i*2654435761u)&0xffffffu;
 for(unsigned i=0;i<W*STRIDE;i++)out[i]=expected[i]=0x12345678;
 for(unsigned x=0;x<W;x++)for(unsigned y=0;y<H;y++)
  expected[x*STRIDE+H-1-y]=src[y*W+x]|0xff000000u;
 clock_t start=clock();
 for(unsigned i=0;i<100;i++)panel_rotate(out,STRIDE,src);
 for(unsigned i=0;i<W*STRIDE;i++)assert(out[i]==expected[i]);
 printf("Host rotated 100 frames in %.3f s (not Q2 timing)\n",(double)(clock()-start)/CLOCKS_PER_SEC);
 PanelPages state;panel_pages_reset(&state,0);
 update(&state,(PanelRect){37,121,60,279});
 update(&state,(PanelRect){0,0,1,1});
 update(&state,(PanelRect){37,121,60,279});
 update(&state,(PanelRect){374,319,375,320});
 for(unsigned i=0;i<100;i++)update(&state,(PanelRect){37,121,60,279});
 /* Simulate a failed pan: reset tracking to actual visible page and force
  * both pages to be repaired before partial writes resume. */
 panel_pages_reset(&state,state.front);
 update(&state,(PanelRect){100,100,120,120});
 update(&state,(PanelRect){37,121,60,279});
 printf("Partial rotation and two-page tracking: exact pixels after 106 updates\n");
 return 0;
}
