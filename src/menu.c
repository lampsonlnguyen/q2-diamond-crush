#include "menu.h"
#include <stdio.h>
#include <string.h>
#include "../build/menu_font.h"
enum { W=375,H=320 };
static uint32_t art[W*H];
static int ready;
static uint32_t blend(uint32_t d,uint32_t s,unsigned a){
 unsigned b=255-a;
 return (((((d>>16)&255)*b+((s>>16)&255)*a)/255)<<16)
 | (((((d>>8)&255)*b+((s>>8)&255)*a)/255)<<8)
 | (((d&255)*b+(s&255)*a)/255);
}
int menu_art_load(const char *path){
 ready=0;FILE *f=fopen(path,"rb");if(!f)return 0;
 char magic[8];int ok=fread(magic,1,8,f)==8&&!memcmp(magic,"DCMENU01",8);
 for(int y=0;ok&&y<H;y++){
  unsigned char row[W*2];if(fread(row,1,sizeof row,f)!=sizeof row){ok=0;break;}
  for(int x=0;x<W;x++){unsigned p=row[2*x]|((unsigned)row[2*x+1]<<8);
   art[y*W+x]=((p>>11)*255/31<<16)|(((p>>5)&63)*255/63<<8)|((p&31)*255/31);}
 }
 if(ok)ok=fgetc(f)==EOF&&!ferror(f);
 fclose(f);return ready=ok;
}
int menu_art(uint32_t *dst){if(!ready)return 0;memcpy(dst,art,sizeof art);return 1;}
static void dot(uint32_t *dst,int x,int y,uint32_t c,unsigned a){
 if(x>=0&&x<W&&y>=0&&y<H&&a)dst[y*W+x]=blend(dst[y*W+x],c,a);
}
void menu_text(uint32_t *dst,const char *s,int cx,int y,uint32_t color){
 int width=0;for(const char *p=s;*p;p++){unsigned c=(unsigned char)*p;if(c>=32&&c<127)width+=fw[c-32];}
 int x=cx-width/2;
 for(;*s;s++){
  unsigned c=(unsigned char)*s;if(c<32||c>=127)continue;c-=32;
  for(int j=0;j<18;j++)for(int i=0;i<20;i++){
   unsigned a=fg[c][j*20+i];if(a){dot(dst,x+i+1,y+j+1,0x09051b,a);dot(dst,x+i,y+j, color,a);}
  }
  x+=fw[c];
 }
}
/* 4x subpixel coverage for the rounded cap. */
static unsigned cover(int x,int y,int w,int h,int rad){
 unsigned n=0;
 for(int sy=0;sy<4;sy++)for(int sx=0;sx<4;sx++){
  int px=x*8+sx*2+1,py=y*8+sy*2+1,r=rad*8;
  int dx=px<r?r-px:px>w*8-r?px-(w*8-r):0;
  int dy=py<r?r-py:py>h*8-r?py-(h*8-r):0;
  if(dx*dx+dy*dy<=r*r)n++;
 }
 return n*255/16;
}
void menu_button(uint32_t *dst,const char *s,int row,int selected,int enabled){
 if(row<0||row>=8)return;
 int y=MENU_TOP+row*MENU_STEP;
 for(int j=0;j<23;j++)for(int i=0;i<MENU_WIDTH;i++){
  unsigned a=cover(i,j,MENU_WIDTH,23,11);if(!a)continue;
  unsigned inner=(i>0&&i<MENU_WIDTH-1&&j>0&&j<22)?cover(i-1,j-1,MENU_WIDTH-2,21,10):0;
  uint32_t edge=selected?0xf4cbff:0x6a7cae;
  uint32_t top=selected?0xae64f8:0x405c98;
  uint32_t bottom=selected?0x31227f:0x121d42;
  uint32_t col=blend(top,bottom,(unsigned)(j*255/22));
  if(j<8)col=blend(col,0xffffff,(unsigned)(65-j*7));
  if(!selected)col=blend(dst[(y+j)*W+MENU_LEFT+i],col,210);
  dot(dst,MENU_LEFT+i,y+j,edge,a);
  dot(dst,MENU_LEFT+i,y+j,col,inner);
 }
 if(selected)for(int j=-5;j<=5;j++)for(int i=0;i<7- (j<0?-j:j);i++)dot(dst,MENU_LEFT+13+i,y+11+j,0xffffff,255);
 menu_text(dst,s,187,y+2,enabled?0xffffff:0xb0b9d3);
}
