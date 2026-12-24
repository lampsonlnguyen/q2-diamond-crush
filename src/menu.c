#include "menu.h"
#include "say.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "../build/menu_font.h"
enum { W=375,H=320 };
static uint32_t art[W*H];
static int ready;
static uint32_t logo[258*58];
static int logo_ready;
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
void menu_capture_logo(const uint32_t *src){
 for(int y=0;y<58;y++)memcpy(logo+y*258,src+y*W+(W-258)/2,258*sizeof *src);
 logo_ready=1;
}
void menu_background(uint32_t *dst,const uint32_t *scene){
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  unsigned glow=(unsigned)(160-(y>160?y-160:160-y));
  uint32_t base=((17+glow/12)<<16)|((13+glow/16)<<8)|(42+glow/5);
  uint32_t c=scene?blend(base,scene[y*W+x],100):base;
  if(x>=28&&x<W-28&&y>=62&&y<286)c=blend(c,0x100d29,205);
  if(x>=28&&x<W-28&&(y==62||y==285))c=blend(c,0xc7a36a,170);
  dst[y*W+x]=c;
 }
 if(logo_ready){
  /* Fade the opaque title crop into the surrounding scene at its edges. */
  for(int y=0;y<58;y++)for(int x=0;x<258;x++){
   int edge=x<129?x:257-x;if(y<edge)edge=y;if(57-y<edge)edge=57-y;
   unsigned a=edge>=8?255:(unsigned)edge*255/8;
   dot(dst,(W-258)/2+x,y,logo[y*258+x],a);
  }
 }else menu_text(dst,"Diamond Crush",MENU_CENTER,16,0xffdfa0);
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
/* Returns the width drawn. In another language than English a long line shrinks to its place: the
 * screen, or on the board (centre 220) the panel there. */
static int text(uint32_t *dst,const char *s,int cx,int y,uint32_t color,int uppercase){
 int side=cx<W-cx?cx:W-cx,room=uppercase?MENU_WIDTH-44:cx==220?228:2*side-8;
 int width=say(dst,W,H,s,cx,y,15,room,color,0x09051b);
 if(width)return width;
 width=menu_text_width(s,uppercase);
 int x=cx-width/2;
 for(;*s;s++){
  unsigned c=letter((unsigned char)*s,uppercase);if(c<32||c>=127)continue;c-=32;
  for(int j=0;j<18;j++)for(int i=0;i<20;i++){
   unsigned a=fg[c][j*20+i];if(a){dot(dst,x+i+1,y+j+1,0x09051b,a);dot(dst,x+i,y+j, color,a);}
  }
  x+=fw[c];
 }
 return width;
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
 uint32_t color=enabled?(selected?0xffe4a0:0xe9e5ff):0xb0b9d3;
 if(selected){
  for(int j=0;j<24;j++)for(int i=MENU_LEFT+8;i<MENU_LEFT+MENU_WIDTH-8;i++){
   unsigned a=(unsigned)(12-(j>12?j-12:12-j))*7;
   dot(dst,i,y+j,0x88603b,a);
  }
  for(int j=-4;j<=4;j++)for(int i=-4;i<=4;i++){
   int ax=i<0?-i:i,ay=j<0?-j:j;
   if(ax+ay<=4)dot(dst,MENU_LEFT+15+i,y+9+j,j<0?0xffefb0:0xc18b42,255);
  }
 }
 int width=text(dst,s,MENU_CENTER,y,color,1);
 if(selected){
  if(width>MENU_WIDTH-4)width=MENU_WIDTH-4;
  int x=MENU_CENTER-width/2;
  for(int i=0;i<width;i++)dot(dst,x+i,y+19,0xe8b85c,255);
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
/* Q2 Pod playback.c: 28 raw units at 50%, fixed-point sixteenths. */
static int wheel_units=28*16;
static char *trim(char *s){
 while(isspace((unsigned char)*s))s++;
 char *end=s+strlen(s);
 while(end>s&&isspace((unsigned char)end[-1]))*--end=0;
 return s;
}
int wheel_config_load(const char *path){
 int pct=50,in_section=0;
 FILE *f=fopen(path,"r");
 if(f){
  char line[512];
  while(fgets(line,sizeof line,f)){
   char *p=trim(line);
   if(*p=='['){in_section=!strcmp(p,"[Q2POD]");continue;}
   if(!in_section)continue;
   char *eq=strchr(p,'=');if(!eq)continue;
   *eq=0;if(strcmp(trim(p),"WHEELSENSITIVITY"))continue;
   char *v=trim(eq+1),canonical[16];int n=atoi(v);
   snprintf(canonical,sizeof canonical,"%d",n);
   if(n>=10&&n<=200&&n%10==0&&!strcmp(v,canonical))pct=n;
   break;
  }
  fclose(f);
 }
 wheel_units=(28*16*50+pct/2)/pct;
 return pct;
}
int wheel_steps(int delta,int *remainder){
 if(delta>200)delta=200;
 if(delta< -200)delta=-200;
 if((delta<0&&*remainder>0)||(delta>0&&*remainder<0))*remainder=0;
 int total=*remainder+delta*16;
 int steps=total/wheel_units;
 *remainder=total%wheel_units;
 return steps;
}
int menu_wheel(int row,unsigned count,int delta,int *remainder){
 if(!count||count>MENU_MAX_ROWS){*remainder=0;return 0;}
 row=menu_move(row,count,0);
 if((row==0&&delta<0)||(row==(int)count-1&&delta>0)){
  *remainder=0;return row;
 }
 int steps=wheel_steps(delta,remainder);
 if(!steps)return row;
 int next=row+steps;
 if(next<=0){*remainder=0;return 0;}
 if(next>=(int)count-1){*remainder=0;return (int)count-1;}
 return next;
}

/* The same navy palette, centered lettering and underline as the game menu.
 * No original resources, title atlas, or additional image allocations needed.
 * Small decorative diamond motifs are UI ornament, not substitute gem art. */
void menu_resource_notice(uint32_t *dst,ResourceNotice notice){
 if((unsigned)notice>=NOTICE_COUNT)return;
 static const char *const headings[]={"NO BEJEWELED .IPG","WRONG .IPG","MISSING GEM TEXTURES"};
 static const char *const lines[][4]={
  {"Copy your Bejeweled 1.0.ipg","into this folder on the SD card:","Then start Diamond Crush again.",""},
  {"The .ipg is not Bejeweled 1.0","or could not be read.","Copy a valid Bejeweled 1.0.ipg","into this folder:"},
  {"The game installation is incomplete.","Reinstall Diamond Crush from","the App Store or release ZIP.",""}
 };
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  unsigned glow=(unsigned)(160-(y>160?y-160:160-y));
  dst[y*W+x]=((13+glow/24)<<16)|((20+glow/18)<<8)|(46+glow/5);
 }
 /* Framed content inside the panel's safe area. */
 for(int y=55;y<265;y++)for(int x=28;x<W-28;x++){
  unsigned edge=x==28||x==W-29||y==55||y==264;
  dst[y*W+x]=edge?0x52649c:blend(dst[y*W+x],0x11183b,110);
 }
 for(int x=44;x<W-44;x++){
  dst[104*W+x]=0x52649c;dst[234*W+x]=0x52649c;
 }
 for(int y=-5;y<=5;y++)for(int x=-5;x<=5;x++){
  int ax=x<0?-x:x,ay=y<0?-y:y;
  if(ax+ay<=5){
   uint32_t color=ax+ay==5?0xb9d3ff:y<0?0x8aaef1:0x4866ae;
   dst[(104+y)*W+MENU_CENTER+x]=color;
  }
 }
 menu_text(dst,"Diamond Crush",MENU_CENTER,27,0xe4eeff);
 text(dst,headings[notice],MENU_CENTER,77,0xffffff,1);
 if(q2l_on()&&notice!=NOTICE_NO_GEMS){   /* the same steps for a missing and a wrong file */
  menu_text(dst,lines[NOTICE_NO_IPG][0],MENU_CENTER,117,0xe1e8ff);
  menu_text(dst,"Bejeweled 1.0.ipg",MENU_CENTER,136,0xffffff);
  menu_text(dst,lines[NOTICE_NO_IPG][1],MENU_CENTER,158,0xe1e8ff);
  menu_text(dst,lines[NOTICE_NO_IPG][2],MENU_CENTER,207,0xe1e8ff);
 }else if(q2l_on()){
  menu_text(dst,"See diamond-crush.log",MENU_CENTER,136,0xe1e8ff);
 }else if(notice==NOTICE_WRONG_IPG){
  for(int i=0;i<4;i++)menu_text(dst,lines[notice][i],MENU_CENTER,117+i*19,0xe1e8ff);
 }else{
  menu_text(dst,lines[notice][0],MENU_CENTER,117,0xe1e8ff);
  menu_text(dst,lines[notice][1],MENU_CENTER,136,0xe1e8ff);
  if(notice==NOTICE_NO_IPG)menu_text(dst,lines[notice][2],MENU_CENTER,202,0xe1e8ff);
  else menu_text(dst,lines[notice][2],MENU_CENTER,155,0xe1e8ff);
 }
 int path_y=q2l_on()&&notice!=NOTICE_NO_GEMS?181:notice==NOTICE_WRONG_IPG?198:notice==NOTICE_NO_GEMS?181:164;
 int path_width=(q2l_on()?q2l_width("/.diamond-crush",15):menu_text_width("/.diamond-crush",0))+24;
 for(int y=path_y-1;y<path_y+21;y++)for(int x=MENU_CENTER-path_width/2;x<MENU_CENTER+(path_width+1)/2;x++)
  dst[y*W+x]=0x293b70;
 menu_text(dst,"/.diamond-crush",MENU_CENTER,path_y,0xffffff);
 menu_text(dst,notice==NOTICE_NO_GEMS&&!q2l_on()?"See diamond-crush.log":"Return or Centre to leave",MENU_CENTER,241,0xc3d2f5);
 if(notice==NOTICE_NO_GEMS&&!q2l_on())menu_text(dst,"Return or Centre to leave",MENU_CENTER,275,0xc3d2f5);
}
