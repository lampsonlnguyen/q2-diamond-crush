#include "game.h"
#include <assert.h>
#include <string.h>
int main(void){
 Game g,h; uint8_t mask[64]; unsigned base,a,b; Move m;
 for(unsigned seed=0;seed<1000;seed++){
  assert(game_init(&g,seed)); assert(game_init(&h,seed));
  assert(!memcmp(g.cell,h.cell,64)); assert(!game_matches(&g,mask,&base));
  assert(game_hint(&g,&a,&b)); h=g;
  assert(!game_swap(&g,7,8,&m)); assert(!memcmp(&g,&h,sizeof g));
  assert(!game_swap(&g,64,0,&m)); assert(game_swap(&g,a,b,&m)==1);
  assert(m.removed>=3 && m.points>=10 && g.score==m.points);
  assert(!game_matches(&g,mask,&base));
  for(unsigned i=0;i<64;i++)assert(g.cell[i]>=1&&g.cell[i]<=7);
 }
 assert(game_cascade_points(10,1)==10&&game_cascade_points(20,2)==40&&game_cascade_points(30,3)==90&&game_cascade_points(30,7)==90);
 assert(game_score_add((uint64_t)-1-4,10)==(uint64_t)-1);
 assert(game_init(&g,42));g.score=(uint64_t)-1-1;assert(game_hint(&g,&a,&b));assert(game_swap(&g,a,b,&m)==1&&g.score==(uint64_t)-1);
 memset(&g,0,sizeof g); assert(!game_hint(&g,0,0));
 for(unsigned n=3;n<=5;n++){memset(&g,0,sizeof g);memset(g.cell,1,n);assert(game_matches(&g,mask,&base)==n);assert(base==10*(n-2));}
 memset(&g,0,sizeof g);g.cell[0]=g.cell[1]=g.cell[2]=g.cell[8]=g.cell[16]=1;
 assert(game_matches(&g,mask,&base)==5 && base==20);
 return 0;
}
