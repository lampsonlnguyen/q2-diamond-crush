#include "title.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef struct {
 uint32_t base[TITLE_W*TITLE_H],header[TITLE_HW*TITLE_HH];
 uint8_t gem[TITLE_GW*TITLE_GH*4];
} TitleArt;
static TitleArt *art;
void title_unload(void){free(art);art=0;}
static uint32_t unpack(unsigned v){
 return 0xff000000u|((v>>11)*255/31<<16)|(((v>>5)&63)*255/63<<8)|((v&31)*255/31);
}
static int plane(FILE *f,uint32_t *dst,unsigned w,unsigned h){
 uint8_t row[TITLE_W*2];
 for(unsigned y=0;y<h;y++){
  if(fread(row,1,w*2,f)!=w*2)return 0;
  for(unsigned x=0;x<w;x++)dst[y*w+x]=unpack(row[x*2]|((unsigned)row[x*2+1]<<8));
 }
 return 1;
}
int title_load(const char *path){
 title_unload();FILE *f=fopen(path,"rb");if(!f)return 0;
 char magic[8];
 if(fread(magic,1,8,f)!=8||memcmp(magic,"DCTITLE1",8)){fclose(f);return 0;}
 art=malloc(sizeof *art);if(!art){fclose(f);return 0;}
 int ok=plane(f,art->base,TITLE_W,TITLE_H)
 &&fread(art->gem,1,sizeof art->gem,f)==sizeof art->gem
 &&plane(f,art->header,TITLE_HW,TITLE_HH)&&fgetc(f)==EOF&&!ferror(f);
 fclose(f);if(!ok)title_unload();return ok;
}
static uint32_t blend(uint32_t old,unsigned r,unsigned g,unsigned b,unsigned a){
 unsigned inv=255-a;
 return 0xff000000u|(((r*a+((old>>16)&255)*inv+127)/255)<<16)
 |(((g*a+((old>>8)&255)*inv+127)/255)<<8)|((b*a+(old&255)*inv+127)/255);
}
static void pixel(uint32_t *dst,int x,int y,unsigned a){
 if(x<0||x>=TITLE_W||y<0||y>=TITLE_H)return;
 uint32_t *p=&dst[y*TITLE_W+x];*p=blend(*p,231,240,255,a);
}
static void star(uint32_t *dst,int x,int y,int radius,unsigned a){
 for(int d=-radius;d<=radius;d++){
  unsigned fall=a*(unsigned)(radius+1-(d<0?-d:d))/(unsigned)(radius+1);
  pixel(dst,x+d,y,fall);pixel(dst,x,y+d,fall);
 }
}
void title_frame(uint32_t *dst,unsigned frame){
 if(!art)return;
 memcpy(dst,art->base,sizeof art->base);
 /* Gentle, periodic motion from the original placement. No fake progress bar. */
 static const int dy[]={0,-1,-2,-3,-4,-3,-2,-1,0,1,2,3,4,3,2,1};
 int oy=123+dy[frame%16];
 for(int y=0;y<TITLE_GH;y++)for(int x=0;x<TITLE_GW;x++){
  const uint8_t *s=art->gem+(y*TITLE_GW+x)*4;
  if(s[3]){uint32_t *p=dst+(oy+y)*TITLE_W+155+x;*p=blend(*p,s[0],s[1],s[2],s[3]);}
 }
 unsigned t=frame%24;
 star(dst,170,oy+16,2+(int)(t%4),120+t*4);
 star(dst,181,52,2+(int)((frame/2)%4),105);
 /* Moving highlights track the orbital paths rather than replacing the scenery. */
 static const short orbit[][2]={{72,193},{93,182},{120,174},{148,170},{178,169},{210,171},{239,177},{263,187},{276,197},{280,207},{270,217},{250,224},{221,230},{189,232},{157,231},{127,226},{103,218},{84,208}};
 unsigned at=(frame/2)% (sizeof orbit/sizeof *orbit);
 for(unsigned i=0;i<4;i++){unsigned j=(at+sizeof orbit/sizeof *orbit-i)%(sizeof orbit/sizeof *orbit);star(dst,orbit[j][0],orbit[j][1],i?1:3,170-i*35);}
}
void title_header(uint32_t *dst){
 if(!art)return;
 for(unsigned y=0;y<TITLE_HH;y++)memcpy(dst+y*TITLE_W+(TITLE_W-TITLE_HW)/2,art->header+y*TITLE_HW,TITLE_HW*4);
}
