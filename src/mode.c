#include "mode.h"
#include <string.h>
int session_start(Session *s,int action,uint32_t seed){
 memset(s,0,sizeof *s);s->action=!!action;s->level=1;s->bonus=action?ACTION_START:0;
 return game_init(&s->game,seed);
}
static void drain(Session *s,unsigned ms){
 if(s->over)return;
 if(s->action){
  /* Preserve fractional drain across ticks without changing the save layout. */
  uint64_t total=(uint64_t)ms*(s->level<23?1+(s->level-1)/2:12)+s->drain_remainder;
  uint64_t drain=total/10;s->drain_remainder=(unsigned)(total%10);
  if(drain>=s->bonus){s->bonus=0;s->over=1;}else s->bonus-=(unsigned)drain;
 }
}
void session_tick(Session *s,unsigned ms){
 if(s->over)return;
 s->idle_ms=ms>HINT_MS-s->idle_ms?HINT_MS:s->idle_ms+ms;
 drain(s,ms);
}
void session_charge_animation(Session *s,unsigned ms){drain(s,ms);}
uint64_t session_score_after(uint64_t start,uint64_t base_points,unsigned level){
 if(!level)return start;
 if(base_points>((uint64_t)-1)/level)return (uint64_t)-1;
 return game_score_add(start,base_points*level);
}
int session_swap_frames(Session *s,unsigned a,unsigned b,Move *out,GameFrame frame,void *ctx){
 if(out)*out=(Move){0};
 if(s->over)return 0;
 uint64_t before=s->game.score;
 Move m;int rc=game_swap_frames(&s->game,a,b,&m,frame,ctx);
 s->idle_ms=0;if(rc!=1)return rc;
 s->game.score=session_score_after(before,m.points,s->level);
 /* The original manual explicitly ties advancement to a full Bonus Bar
  * in both modes, and larger sets/combos replenish more. Rates are tuned,
  * not extracted from the executable. The Action bar resets below full. */
 unsigned gain=(unsigned)(m.points*66);
 if(s->action){
  if(gain>=BONUS_MAX-s->bonus){
   if(s->level<100)s->level++;
   s->bonus=ACTION_START;
   s->drain_remainder=0;
  }else s->bonus+=gain;
 }else{
  s->bonus+=gain;
  while(s->bonus>=BONUS_MAX){s->bonus-=BONUS_MAX;if(s->level<100)s->level++;}
 }
 if(!game_hint(&s->game,0,0)){
  if(!s->action)s->over=1;
  else {uint64_t score=s->game.score;uint32_t seed=s->game.rng;
   if(!game_init(&s->game,seed))s->over=1;
   s->game.score=score;}
 }
 if(out)*out=m;
 return 1;
}

int session_swap(Session *s,unsigned a,unsigned b,Move *out){return session_swap_frames(s,a,b,out,0,0);}
