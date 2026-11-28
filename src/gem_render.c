#include "gem_render.h"
/* Exact floor(n/255), for 0 <= n <= 65025. Avoid divisions in the hot loop. */
static inline unsigned div255(unsigned n){return (n+1+(n>>8))>>8;}
static inline uint32_t blend(uint32_t d,uint32_t c){
 unsigned a=c>>24;
 if(!a)return d;
 if(a==255)return c&0xffffffu;
 unsigned b=255-a;
 return (div255((c>>16&255)*a+(d>>16&255)*b)<<16)|
        (div255((c>>8&255)*a+(d>>8&255)*b)<<8)|
         div255((c&255)*a+(d&255)*b);
}
static inline int max(int a,int b){return a>b?a:b;}
static inline int min(int a,int b){return a<b?a:b;}
void gem_render_init(GemRender *r,const uint32_t src[GEM_COUNT][GEM_PIXELS]){
 for(unsigned v=0;v<GEM_COUNT;v++){
  for(int j=0;j<BOARD_GEM_SIZE;j++){
   int first=BOARD_GEM_SIZE,end=0;
   for(int i=0;i<BOARD_GEM_SIZE;i++){
    uint32_t c=src[v][(j*28/BOARD_GEM_SIZE)*28+i*28/BOARD_GEM_SIZE];
    r->pixel[v][j*BOARD_GEM_SIZE+i]=c;
    if(c>>24){if(i<first)first=i;end=i+1;}
   }
   r->first[v][j]=(uint8_t)first;r->end[v][j]=(uint8_t)end;
  }
 }
}
void gem_render_draw(const GemRender *r,uint32_t *dst,unsigned v,int x,int y,int left,int top,int right,int bottom){
 if(v<1||v>GEM_COUNT)return;
 v--;
 x-=BOARD_GEM_SIZE/2;y-=BOARD_GEM_SIZE/2;
 int i0=max(0,max(0,left)-x),i1=min(BOARD_GEM_SIZE,min(GAME_W,right)-x);
 int j0=max(0,max(0,top)-y),j1=min(BOARD_GEM_SIZE,min(GAME_H,bottom)-y);
 if(i0>=i1||j0>=j1)return;
 for(int j=j0;j<j1;j++){
  int a=max(i0,r->first[v][j]),b=min(i1,r->end[v][j]);
  if(a>=b)continue;
  const uint32_t *in=r->pixel[v]+j*BOARD_GEM_SIZE+a;
  uint32_t *out=dst+(y+j)*GAME_W+(x+a);
  for(int i=a;i<b;i++,in++,out++)*out=blend(*out,*in);
 }
}
void gem_render_fade(const uint32_t *src,uint32_t *dst,int x,int y,int size,unsigned opacity,int left,int top,int right,int bottom){
 if(size<1||size>BOARD_GEM_SIZE||!opacity||opacity>255)return;
 x-=size/2;y-=size/2;
 int i0=max(0,max(0,left)-x),i1=min(size,min(GAME_W,right)-x);
 int j0=max(0,max(0,top)-y),j1=min(size,min(GAME_H,bottom)-y);
 if(i0>=i1||j0>=j1)return;
 /* Precompute horizontal mapping once; no variable division per pixel. */
 unsigned col[BOARD_GEM_SIZE];
 for(int i=i0;i<i1;i++)col[i]=(unsigned)(i*28/size);
 for(int j=j0;j<j1;j++){
  const uint32_t *in=src+(j*28/size)*28;
  uint32_t *out=dst+(y+j)*GAME_W+(x+i0);
  for(int i=i0;i<i1;i++,out++){
   uint32_t c=in[col[i]];
   unsigned a=div255((c>>24)*opacity);
   if(a)*out=blend(*out,(a<<24)|(c&0xffffffu));
  }
 }
}
