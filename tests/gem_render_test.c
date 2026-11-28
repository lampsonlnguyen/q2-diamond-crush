#include "gem_render.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
static uint32_t source[GEM_COUNT][GEM_PIXELS],actual[GAME_W*GAME_H],expected[GAME_W*GAME_H];
static GemRender cache;
static unsigned rng=1;
static unsigned random32(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static void reference(unsigned v,int x,int y,int size,unsigned opacity,int l,int t,int r,int b){
 for(int j=0;j<size;j++){
  int yy=y+j-size/2;if(yy<t||yy>=b||yy<0||yy>=GAME_H)continue;
  for(int i=0;i<size;i++){
   int xx=x+i-size/2;if(xx<l||xx>=r||xx<0||xx>=GAME_W)continue;
   uint32_t c=source[v-1][(j*28/size)*28+i*28/size];
   unsigned a=(c>>24)*opacity/255;
   expected[yy*GAME_W+xx]=gem_atlas_blend(expected[yy*GAME_W+xx],(a<<24)|(c&0xffffffu));
  }
 }
}
int main(void){
 for(unsigned v=0;v<GEM_COUNT;v++)for(unsigned i=0;i<GEM_PIXELS;i++){
  uint32_t c=random32();
  if(i%28<3||i%28>24||i/28<2||i/28>25)c&=0xffffffu;
  else if(i%3==0)c|=0xff000000u;
  source[v][i]=c;
 }
 gem_render_init(&cache,source);
 for(unsigned i=0;i<GAME_W*GAME_H;i++)actual[i]=expected[i]=random32();
 for(unsigned n=0;n<4000;n++){
  unsigned v=1+random32()%GEM_COUNT;
  int x=(int)(random32()%(GAME_W+80))-40,y=(int)(random32()%(GAME_H+80))-40;
  int l=n%2?BOARD_X:0,t=n%2?BOARD_Y:0,r=n%2?BOARD_X+BOARD_SIDE:GAME_W,b=n%2?BOARD_Y+BOARD_SIDE:GAME_H;
  int size=n%3?BOARD_GEM_SIZE:BOARD_GEM_SIZE-4*(int)(n%7);
  unsigned opacity=n%3?255:255-34*(n%7);
  reference(v,x,y,size,opacity,l,t,r,b);
  if(n%3)gem_render_draw(&cache,actual,v,x,y,l,t,r,b);
  else gem_render_fade(source[v-1],actual,x,y,size,opacity,l,t,r,b);
  assert(!memcmp(actual,expected,sizeof actual));
 }
 /* Comparable host-only microbenchmark. Same board positions and alpha. */
 clock_t start=clock();
 for(unsigned n=0;n<200;n++)for(unsigned i=0;i<64;i++)reference(1+i%7,BOARD_X+17+i%8*35,BOARD_Y+17+i/8*35,33,255,BOARD_X,BOARD_Y,BOARD_X+BOARD_SIDE,BOARD_Y+BOARD_SIDE);
 clock_t middle=clock();
 for(unsigned n=0;n<200;n++)for(unsigned i=0;i<64;i++)gem_render_draw(&cache,actual,1+i%7,BOARD_X+17+i%8*35,BOARD_Y+17+i/8*35,BOARD_X,BOARD_Y,BOARD_X+BOARD_SIDE,BOARD_Y+BOARD_SIDE);
 clock_t end=clock();
 assert(!memcmp(actual,expected,sizeof actual));
 printf("Gem rendering: 4000 clipped/faded draws exactly match reference; host 200 boards old %.3fs optimized %.3fs; cache %zu bytes\n",(double)(middle-start)/CLOCKS_PER_SEC,(double)(end-middle)/CLOCKS_PER_SEC,sizeof cache);
 return 0;
}
