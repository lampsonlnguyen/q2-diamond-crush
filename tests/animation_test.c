#include "game.h"
#include <assert.h>
#include <string.h>
typedef struct {unsigned counts[4],chain;uint64_t start,points;} Trace;
static void frame(const Game *g,int phase,const uint8_t mask[64],const int8_t offsets[64],unsigned a,unsigned b,void *ctx){
 Trace *trace=ctx;unsigned *counts=trace->counts;
 assert(g->score==game_score_add(trace->start,trace->points));assert(phase>=0&&phase<=3);counts[phase]++;
 assert(a<64&&b<64);assert(g);
 if(phase==ANIM_CLEAR){assert(mask);unsigned n=0,base;uint8_t expected[64];for(int i=0;i<64;i++)n+=mask[i];assert(n>=3);assert(game_matches(g,expected,&base)==n&&!memcmp(expected,mask,64));trace->points+=game_cascade_points(base,++trace->chain);}
 if(phase==ANIM_FALL){assert(offsets);for(int i=0;i<64;i++)assert(offsets[i]>=0&&offsets[i]<=8);}
}
int main(void){
 for(unsigned seed=1;seed<=100;seed++){Game a,b;Move x,y;unsigned i,j;Trace trace={0};
 assert(game_init(&a,seed));a.score=seed%2?123:(uint64_t)-1-5;b=a;trace.start=a.score;assert(game_hint(&a,&i,&j));
 assert(game_swap(&a,i,j,&x)==1);assert(game_swap_frames(&b,i,j,&y,frame,&trace)==1);
 assert(!memcmp(a.cell,b.cell,64)&&a.score==b.score&&a.rng==b.rng);
 assert(x.points==y.points&&trace.points==x.points&&trace.counts[0]==1&&trace.counts[1]==x.cascades&&trace.counts[2]==x.cascades);
 }
 return 0;
}
