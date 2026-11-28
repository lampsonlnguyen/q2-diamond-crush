#include "game.h"
#include <assert.h>
#include <string.h>
static void frame(const Game *g,int phase,const uint8_t mask[64],const int8_t offsets[64],unsigned a,unsigned b,void *ctx){
 unsigned *counts=ctx;assert(phase>=0&&phase<=3);counts[phase]++;
 assert(a<64&&b<64);assert(g);
 if(phase==ANIM_CLEAR){assert(mask);unsigned n=0;for(int i=0;i<64;i++)n+=mask[i];assert(n>=3);}
 if(phase==ANIM_FALL){assert(offsets);for(int i=0;i<64;i++)assert(offsets[i]>=0&&offsets[i]<=8);}
}
int main(void){
 for(unsigned seed=1;seed<=100;seed++){Game a,b;Move x,y;unsigned i,j,c[4]={0};
 assert(game_init(&a,seed));b=a;assert(game_hint(&a,&i,&j));
 assert(game_swap(&a,i,j,&x)==1);assert(game_swap_frames(&b,i,j,&y,frame,c)==1);
 assert(!memcmp(a.cell,b.cell,64)&&a.score==b.score&&a.rng==b.rng);
 assert(x.points==y.points&&c[0]==1&&c[1]==x.cascades&&c[2]==x.cascades);
 }
 return 0;
}
