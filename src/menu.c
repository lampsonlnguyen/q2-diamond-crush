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
static unsigned letter(unsigned c,int uppercase){
 if(uppercase&&c>='a'&&c<='z')c-='a'-'A';
 return c;
}
int menu_text_width(const char *s,int uppercase){
 int width=0;
 for(;*s;s++){unsigned c=letter((unsigned char)*s,uppercase);if(c>=32&&c<127)width+=fw[c-32];}
 return width;
}
static void text(uint32_t *dst,const char *s,int cx,int y,uint32_t color,int uppercase){
 int x=cx-menu_text_width(s,uppercase)/2;
 for(;*s;s++){
  unsigned c=letter((unsigned char)*s,uppercase);if(c<32||c>=127)continue;c-=32;
  for(int j=0;j<18;j++)for(int i=0;i<20;i++){
   unsigned a=fg[c][j*20+i];if(a){dot(dst,x+i+1,y+j+1,0x09051b,a);dot(dst,x+i,y+j, color,a);}
  }
  x+=fw[c];
 }
}
void menu_text(uint32_t *dst,const char *s,int cx,int y,uint32_t color){text(dst,s,cx,y,color,0);}
int menu_row_y(unsigned count,unsigned row){
 if(!count||count>MENU_MAX_ROWS||row>=count)return -1;
 int height=(int)(count-1)*MENU_STEP+MENU_ROW_H;
 return MENU_FIRST_Y+(MENU_LAST_Y-MENU_FIRST_Y-height)/2+(int)row*MENU_STEP;
}
int menu_hit(unsigned count,int x,int y){
 if(x<MENU_LEFT||x>=MENU_LEFT+MENU_WIDTH)return -1;
 for(unsigned row=0;row<count&&row<MENU_MAX_ROWS;row++){
  int top=menu_row_y(count,row);
  if(top>=0&&y>=top&&y<top+MENU_ROW_H)return (int)row;
 }
 return -1;
}
/* Original replay evidence confirms uppercase labels and selection underline.
 * The actual font and underline color are not yet recovered. No new art. */
void menu_button(uint32_t *dst,const char *s,unsigned count,unsigned row,int selected,int enabled){
 int y=menu_row_y(count,row);if(y<0)return;
 uint32_t color=enabled?0xffffff:0xb0b9d3;
 text(dst,s,MENU_CENTER,y,color,1);
 if(selected){
  int width=menu_text_width(s,1);
  if(width>MENU_WIDTH-4)width=MENU_WIDTH-4;
  int x=MENU_CENTER-width/2;
  for(int i=0;i<width;i++)dot(dst,x+i,y+19,color,255);
 }
}

int menu_move(int row,unsigned count,int direction){
 if(!count||count>MENU_MAX_ROWS)return 0;
 if(row<0)row=0;
 if(row>=(int)count)row=(int)count-1;
 if(direction<0&&row>0)return row-1;
 if(direction>0&&row+1<(int)count)return row+1;
 return row;
}
int menu_wheel(int row,unsigned count,int delta,int *remainder){
 /* Q2 Pod sends signed accumulated raw travel (200 units/turn), not
  * one datagram per physical detent. Retain small fractional motion,
  * but never skip several rows from a single coalesced report. */
 if(!count||count>MENU_MAX_ROWS){*remainder=0;return 0;}
 row=menu_move(row,count,0);
 if(!delta)return row;
 if((row==0&&delta<0)||(row==(int)count-1&&delta>0)){
  *remainder=0;return row;
 }
 if(delta>5)delta=5;
 if(delta< -5)delta=-5;
 /* On reversal do not require motion to cancel old fractional travel. */
 if((delta<0&&*remainder>0)||(delta>0&&*remainder<0))*remainder=0;
 int total=*remainder+delta;
 if(total>=5||total<=-5){
  *remainder=0;return menu_move(row,count,total>0?1:-1);
 }
 *remainder=total;return row;
}
