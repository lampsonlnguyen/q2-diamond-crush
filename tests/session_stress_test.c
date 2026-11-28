#include "mode.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void stable(const Session *s){
 uint8_t mask[64];unsigned base;
 assert(s->level>=1&&s->level<=100&&s->bonus<=BONUS_MAX);
 assert(s->drain_remainder<=9&&s->idle_ms<=HINT_MS);
 assert(s->game.rng);
 for(unsigned i=0;i<64;i++)assert(s->game.cell[i]>=1&&s->game.cell[i]<=GEM_TYPES);
 assert(!game_matches(&s->game,mask,&base));
 if(!s->over)assert(game_hint(&s->game,0,0));
}
int main(void){
 unsigned total[2]={0},maxlevel[2]={0},combos[2]={0};
 for(int action=0;action<2;action++)for(unsigned seed=1;seed<=32;seed++){
  Session s,t;assert(session_start(&s,action,seed));t=s;
  for(unsigned i=0;i<250&&!s.over;i++){
   unsigned ms=500+(i%7)*250;
   session_tick(&s,ms);session_tick(&t,ms);
   assert(s.bonus==t.bonus&&s.over==t.over);
   stable(&s);if(s.over)break;
   unsigned a,b;assert(game_hint(&s.game,&a,&b));
   Game before=s.game;Move m,n;
   assert(!session_swap(&s,7,8,&m));assert(!memcmp(&before,&s.game,sizeof before));
   assert(!session_swap(&t,7,8,&n));
   unsigned level=s.level;
   assert(session_swap(&s,a,b,&m)==1);assert(session_swap(&t,a,b,&n)==1);
   assert(s.game.score-before.score==m.points*level);
   assert(s.game.score==t.game.score&&s.game.rng==t.game.rng&&!memcmp(s.game.cell,t.game.cell,64));
   assert(s.bonus==t.bonus&&s.level==t.level&&s.over==t.over&&m.points==n.points);
   stable(&s);total[action]++;combos[action]+=m.cascades>1;
   if(s.level>maxlevel[action])maxlevel[action]=s.level;
  }
 }
 for(unsigned a=0;a<2;a++){printf("mode=%u moves=%u combos=%u max_level=%u\n",a,total[a],combos[a],maxlevel[a]);assert(total[a]>=1000&&combos[a]>0&&maxlevel[a]>1);}
 return 0;
}
