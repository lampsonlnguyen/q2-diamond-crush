#include "hud.h"
#include "mode.h"
#include "gem_atlas.h"
#include "board_layout.h"
enum { W=375,H=320 };
unsigned hud_meter_step(unsigned shown,unsigned target,unsigned ms){
 if(shown>BONUS_MAX)shown=BONUS_MAX;
 if(target>BONUS_MAX)target=BONUS_MAX;
 unsigned step=ms>1000?12000:ms*12;
 if(shown<target)return target-shown<=step?target:shown+step;
 return shown-target<=step?target:shown-step;
}
static void dot(uint32_t *dst,int x,int y,uint32_t rgb,unsigned alpha){
 if(x>=0&&x<W&&y>=0&&y<H)dst[y*W+x]=gem_atlas_blend(dst[y*W+x],(alpha<<24)|rgb);
}
static uint32_t mix(uint32_t a,uint32_t b,unsigned n,unsigned d){
 return ((((a>>16&255)*(d-n)+(b>>16&255)*n)/d)<<16)
 |((((a>>8&255)*(d-n)+(b>>8&255)*n)/d)<<8)
 |(((a&255)*(d-n)+(b&255)*n)/d);
}
/* Reconstructed frame geometry from the supplied original gameplay screenshot:
 * an oval score capsule, a smaller level lobe and a narrow rounded tube. */
static void oval(uint32_t *dst,int cx,int cy,int rx,int ry,uint32_t top,uint32_t bottom){
 int limit=rx*rx*ry*ry,inner=(rx-2)*(rx-2)*(ry-2)*(ry-2);
 for(int y=-ry;y<=ry;y++)for(int x=-rx;x<=rx;x++){
  int d=x*x*ry*ry+y*y*rx*rx;
  if(d>limit)continue;
  int inside=x*x*(ry-2)*(ry-2)+y*y*(rx-2)*(rx-2)<=inner;
  uint32_t c=inside?mix(top,bottom,(unsigned)(y+ry),(unsigned)(ry*2)):y<0?0xb9c6f7:0x435477;
  if(inside&&y< -ry/2)c=mix(c,0xd6e1ff,1,4);
  dot(dst,cx+x,cy+y,c,245);
 }
}
unsigned hud_meter_height(unsigned bonus){
 if(bonus>BONUS_MAX)bonus=BONUS_MAX;
 return bonus*137u/BONUS_MAX;
}
void hud_meter_draw(uint32_t *dst,unsigned bonus,int warning){
 /* Rounded metallic casing and dark recessed glass. */
 for(int y=121;y<=278;y++)for(int x=HUD_CENTER-11;x<=HUD_CENTER+11;x++){
  int dx=x-HUD_CENTER,dy=y<132?y-132:y>267?y-267:0;
  int d=dx*dx+dy*dy;if(d>121)continue;
  uint32_t c=d>81?(dx<0?0x97b6da:0x354664):d>49?0x566f9b:0x15213d;
  dot(dst,x,y,c,245);
 }
 unsigned h=hud_meter_height(bonus);
 for(unsigned j=0;j<h;j++)for(int x=HUD_CENTER-6;x<=HUD_CENTER+6;x++){
  int y=269-(int)j,dx=x-HUD_CENTER,dy=y>264?y-264:0;
  if(dx*dx+dy*dy>49)continue;
  unsigned light=(unsigned)(6-(dx<0?-dx:dx));
  uint32_t c=warning?mix(0xd43b28,0xffd67a,light,6):mix(0x79ac25,0xe9ff8b,light,6);
  if(j+2>=h)c=mix(c,0xffffff,1,2);
  dot(dst,x,y,c,255);
 }
}
void hud_frame(uint32_t *dst,unsigned bonus,int warning){
 oval(dst,HUD_CENTER,91,18,16,0x485794,0x17264f);
 oval(dst,HUD_CENTER,59,43,19,0x7473cf,0x23105a);
 hud_meter_draw(dst,bonus,warning);
}
