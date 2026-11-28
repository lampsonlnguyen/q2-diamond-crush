#include "panel.h"
enum { W=375,H=320,TILE=8 };
void panel_rotate_region(uint32_t *dst,unsigned stride,const uint32_t *src,PanelRect r){
 if(r.x1>W)r.x1=W;
 if(r.y1>H)r.y1=H;
 if(panel_rect_empty(r))return;
 /* Small tiles reuse source cache lines instead of repeatedly walking
  * the entire source framebuffer in column order. */
 for(unsigned x0=r.x0;x0<r.x1;x0+=TILE)for(unsigned y0=r.y0;y0<r.y1;y0+=TILE){
  unsigned xe=x0+TILE<r.x1?x0+TILE:r.x1,ye=y0+TILE<r.y1?y0+TILE:r.y1;
  for(unsigned x=x0;x<xe;x++){
   uint32_t *out=dst+x*stride+H-1-y0;
   const uint32_t *in=src+y0*W+x;
   for(unsigned y=y0;y<ye;y++){*out=*in|0xff000000u;if(y+1<ye){out--;in+=W;}}
  }
 }
}

int panel_rect_empty(PanelRect r){return r.x0>=r.x1||r.y0>=r.y1;}
PanelRect panel_rect_full(void){return (PanelRect){0,0,W,H};}
void panel_rotate(uint32_t *dst,unsigned stride,const uint32_t *src){
 panel_rotate_region(dst,stride,src,panel_rect_full());
}
static PanelRect unite(PanelRect a,PanelRect b){
 if(panel_rect_empty(a))return b;
 if(panel_rect_empty(b))return a;
 return (PanelRect){a.x0<b.x0?a.x0:b.x0,a.y0<b.y0?a.y0:b.y0,
                    a.x1>b.x1?a.x1:b.x1,a.y1>b.y1?a.y1:b.y1};
}
void panel_pages_reset(PanelPages *p,unsigned front){
 p->front=front&1;
 p->pending[0]=p->pending[1]=panel_rect_full();
}
PanelRect panel_pages_prepare(PanelPages *p,PanelRect changed){
 p->pending[0]=unite(p->pending[0],changed);
 p->pending[1]=unite(p->pending[1],changed);
 return p->pending[p->front^1];
}
void panel_pages_commit(PanelPages *p){
 p->front^=1;
 p->pending[p->front]=(PanelRect){0,0,0,0};
}
