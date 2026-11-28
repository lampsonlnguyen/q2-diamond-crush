#include "original.h"
#include <string.h>
#include <stdlib.h>
enum { W=375,H=320,MAX=216*56 };
typedef struct { unsigned w,h; uint32_t *px; } Graphic;
static Graphic messages[6],digits[10];
static int ready;
int original_ready(void){return ready;}
void original_unload(void){
 for(unsigned i=0;i<6;i++){free(messages[i].px);messages[i]=(Graphic){0};}
 for(unsigned i=0;i<10;i++){free(digits[i].px);digits[i]=(Graphic){0};}
 ready=0;
}
unsigned original_pixel_bytes(void){
 unsigned total=0;
 for(unsigned i=0;i<6;i++)total+=messages[i].w*messages[i].h*4;
 for(unsigned i=0;i<10;i++)total+=digits[i].w*digits[i].h*4;
 return total;
}
static int load_graphic(Resource bank,unsigned id,Graphic *g,uint32_t *scratch){
 unsigned w,h;
 if(!ro_sprite(bank,id,scratch,MAX,&w,&h))return 0;
 uint32_t *p=malloc(w*h*sizeof *p);
 if(!p)return 0;
 memcpy(p,scratch,w*h*sizeof *p);*g=(Graphic){w,h,p};return 1;
}
int original_load(const uint8_t *p,unsigned n){
 original_unload();
 Resource bank;
 uint32_t *scratch=malloc(MAX*sizeof *scratch);
 if(!scratch)return 0;
 int ok=ro_get(p,n,"aBST",1,&bank);
 for(unsigned i=0;ok&&i<6;i++)ok=load_graphic(bank,162+i,&messages[i],scratch);
 if(ok)ok=ro_get(p,n,"aBST",12,&bank);
 for(unsigned i=0;ok&&i<10;i++)ok=load_graphic(bank,169+i,&digits[i],scratch);
 free(scratch);
 if(!ok){original_unload();return 0;}
 return ready=1;
}
static void draw(uint32_t *dst,const Graphic *g,int x,int y,unsigned scale){
 unsigned w=g->w*scale/256,h=g->h*scale/256;
 if(!w||!h)return;
 for(unsigned j=0;j<h;j++)for(unsigned i=0;i<w;i++){
  int xx=x+(int)i,yy=y+(int)j;if(xx<0||xx>=W||yy<0||yy>=H)continue;
  uint32_t c=g->px[(j*g->h/h)*g->w+i*g->w/w],a=c>>24;
  if(!a)continue;
  uint32_t *p=dst+yy*W+xx,d=*p,b=255-a;
  *p=((((c>>16&255)*a+(d>>16&255)*b)/255)<<16)|((((c>>8&255)*a+(d>>8&255)*b)/255)<<8)|(((c&255)*a+(d&255)*b)/255);
 }
}
void original_message(uint32_t *dst,int x,int y,unsigned id,unsigned scale){
 if(!ready||id<162||id>167||!scale||scale>512)return;
 const Graphic *g=&messages[id-162];draw(dst,g,x-(int)(g->w*scale/256)/2,y,scale);
}
void original_number(uint32_t *dst,int x,int y,uint64_t number,unsigned scale){
 if(!ready||!scale||scale>512)return;
 unsigned n=0,ds[20],width=0;
 do{ds[n++]=(unsigned)(number%10);number/=10;}while(number&&n<20);
 for(unsigned i=0;i<n;i++)width+=digits[ds[i]].w*scale/256+1;
 /* Keep even a large score within the original left column. */
 while(width>80&&scale>16){scale=scale*3/4;width=0;for(unsigned i=0;i<n;i++)width+=digits[ds[i]].w*scale/256+1;}
 int at=x-(int)width/2;
 while(n){const Graphic *g=&digits[ds[--n]];draw(dst,g,at,y,scale);at+=(int)(g->w*scale/256+1);}
}
