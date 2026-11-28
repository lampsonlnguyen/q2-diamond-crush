#include "mode.h"
#include <string.h>
int session_start(Session *s,int action,uint32_t seed){
 memset(s,0,sizeof *s);s->action=!!action;s->level=1;s->bonus=action?BONUS_MAX:0;
 return game_init(&s->game,seed);
}
void session_tick(Session *s,unsigned ms){
 if(s->over)return;
 s->idle_ms=ms>HINT_MS-s->idle_ms?HINT_MS:s->idle_ms+ms;
 if(s->action){
  /* Preserve fractional drain across ticks without changing the save layout. */
  uint64_t total=(uint64_t)ms*(s->level<20?s->level+4:24)+s->drain_remainder;
  uint64_t drain=total/10;s->drain_remainder=(unsigned)(total%10);
  if(drain>=s->bonus){s->bonus=0;s->over=1;}else s->bonus-=(unsigned)drain;
 }
}
int session_swap_frames(Session *s,unsigned a,unsigned b,Move *out,GameFrame frame,void *ctx){
 if(s->over)return 0;
 Move m;int rc=game_swap_frames(&s->game,a,b,&m,frame,ctx);
 s->idle_ms=0;if(rc!=1)return rc;
 s->game.score+=m.points*(s->level-1);
 unsigned gain=m.removed*220;
 if(s->action){
  if(gain>=BONUS_MAX-s->bonus)s->bonus=BONUS_MAX;
  else s->bonus+=gain;
  /* Keep the timer separate from progression: a nearly full timer must not
   * award a level for every ordinary match. Thresholds are provisional. */
  while(s->level<100&&s->game.score>=100u*s->level*(s->level+1)/2)s->level++;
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
