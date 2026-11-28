#include "game.h"
#include <string.h>
static unsigned random_gem(Game *g) {
 uint32_t x=g->rng; x^=x<<13; x^=x>>17; x^=x<<5; g->rng=x; return 1+x%GEM_TYPES;
}
unsigned game_matches(const Game *g,uint8_t mask[64],unsigned *base) {
 unsigned n=0; *base=0; memset(mask,0,64);
 for(unsigned axis=0;axis<2;axis++) for(unsigned line=0;line<8;line++){
  for(unsigned p=0;p<8;){
   unsigned i=axis?p*8+line:line*8+p, q=p+1, step=axis?8:1;
   while(q<8 && g->cell[i]==g->cell[i+(q-p)*step])q++;
   if(g->cell[i] && q-p>=3){ *base+=10*(q-p-2); for(unsigned j=p;j<q;j++)mask[i+(j-p)*step]=1; }
   p=q;
  }
 }
 for(unsigned i=0;i<64;i++)n+=mask[i];
 return n;
}
/* Manual: 10/20/30 for sets of 3/4/5, double/triple cascade bonuses.
 * The exact chain-to-multiplier mapping is a compatibility assumption. */
uint64_t game_cascade_points(unsigned base,unsigned chain){
 return (uint64_t)base*(chain>3?3:chain);
}
uint64_t game_score_add(uint64_t score,uint64_t points){
 return points>(uint64_t)-1-score?(uint64_t)-1:score+points;
}
static void swap_cells(Game *g,unsigned a,unsigned b){uint8_t t=g->cell[a];g->cell[a]=g->cell[b];g->cell[b]=t;}
static int adjacent(unsigned a,unsigned b){
 if(a>=64||b>=64)return 0;
 return (a/8==b/8&&(a+1==b||b+1==a))||a+8==b||b+8==a;
}
static int legal(const Game *g,unsigned a,unsigned b){
 if(!adjacent(a,b)||g->cell[a]==g->cell[b])return 0;
 Game t=*g; uint8_t m[64]; unsigned base; swap_cells(&t,a,b);
 game_matches(&t,m,&base); return m[a]||m[b];
}
int game_hint(const Game *g,unsigned *a,unsigned *b){
 for(unsigned i=0;i<64;i++) {
  for(unsigned d=0;d<2;d++) {
   unsigned j=i+(d?8:1);
   if(legal(g,i,j)){if(a)*a=i;if(b)*b=j;return 1;}
  }
 }
 return 0;
}
int game_init(Game *g,uint32_t seed){
 memset(g,0,sizeof *g);g->rng=seed?seed:1;
 for(unsigned attempt=0;attempt<256;attempt++){
  for(unsigned i=0;i<64;i++){
   unsigned v; do{v=random_gem(g);}while((i%8>=2&&g->cell[i-1]==v&&g->cell[i-2]==v)||(i>=16&&g->cell[i-8]==v&&g->cell[i-16]==v));
   g->cell[i]=(uint8_t)v;
  }
  if(game_hint(g,0,0))return 1;
 } return 0;
}
int game_swap_frames(Game *g,unsigned a,unsigned b,Move *out,GameFrame frame,void *ctx){
 Move m={0}; if(out)*out=m; if(!legal(g,a,b)){if(frame&&adjacent(a,b))frame(g,ANIM_REJECT,0,0,a,b,ctx);return 0;}
 Game t=*g; if(frame)frame(g,ANIM_SWAP,0,0,a,b,ctx); swap_cells(&t,a,b); uint8_t mask[64]; unsigned base,n;
 while((n=game_matches(&t,mask,&base))){
  if(m.cascades==256)return -1;
  m.cascades++;m.removed+=n; uint64_t points=game_cascade_points(base,m.cascades);m.points+=points;
  if(frame)frame(&t,ANIM_CLEAR,mask,0,a,b,ctx);
  t.score=game_score_add(t.score,points);
  int8_t offsets[64]={0};
  for(unsigned col=0;col<8;col++){
   int dst=7; for(int row=7;row>=0;row--)if(!mask[row*8+col]){offsets[dst*8+col]=(int8_t)(dst-row);t.cell[dst--*8+col]=t.cell[row*8+col];}
   int drop=dst+1;
   while(dst>=0){offsets[dst*8+col]=(int8_t)drop;t.cell[dst--*8+col]=(uint8_t)random_gem(&t);}
  }
  if(frame)frame(&t,ANIM_FALL,0,offsets,a,b,ctx);
 }
 *g=t;if(out)*out=m;return 1;
}

int game_swap(Game *g,unsigned a,unsigned b,Move *out){return game_swap_frames(g,a,b,out,0,0);}
