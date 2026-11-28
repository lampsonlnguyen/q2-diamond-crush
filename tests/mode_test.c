#include "mode.h"
#include <assert.h>
int main(void){
 Session s;unsigned a,b;Move m;
 assert(session_start(&s,0,42));session_tick(&s,60000);assert(!s.over&&s.bonus==0&&s.idle_ms==HINT_MS);
 assert(game_hint(&s.game,&a,&b));assert(session_swap(&s,a,b,&m)==1);assert(s.game.score>=10&&s.bonus>0&&s.idle_ms==0);
 assert(session_start(&s,1,42));assert(game_hint(&s.game,&a,&b));assert(session_swap(&s,a,b,&m)==1);if(m.points*66<BONUS_MAX-ACTION_START)assert(s.level==1);
 assert(session_start(&s,1,42));s.bonus=BONUS_MAX-1;assert(game_hint(&s.game,&a,&b));assert(session_swap(&s,a,b,&m)==1);assert(s.level==2&&s.bonus==ACTION_START);
 assert(session_start(&s,0,42));s.bonus=BONUS_MAX-1;assert(game_hint(&s.game,&a,&b));assert(session_swap(&s,a,b,&m)==1);assert(s.level>=2&&s.bonus<BONUS_MAX);
 assert(session_start(&s,1,42));session_tick(&s,1000);assert(s.bonus<ACTION_START&&!s.over);
 Session fast=s;fast.level=7;unsigned slow_before=s.bonus,fast_before=fast.bonus;session_tick(&s,1000);session_tick(&fast,1000);assert(fast_before-fast.bonus>slow_before-s.bonus);
 session_tick(&s,100000);assert(s.over&&s.bonus==0);assert(session_swap(&s,0,1,&m)==0);
 Session a1,a2;assert(session_start(&a1,1,42));a2=a1;
 for(unsigned i=0;i<1001;i++)session_tick(&a1,1);
 session_tick(&a2,1001);assert(a1.bonus==a2.bonus&&a1.drain_remainder==a2.drain_remainder);
 /* Charge elapsed animation time without counting it as idle hint time. */
 assert(session_start(&s,1,42));s.idle_ms=99;
 unsigned initial=s.bonus;session_charge_animation(&s,1000);
 assert(s.bonus==initial-100&&s.idle_ms==99);
 session_charge_animation(&s,9);assert(s.drain_remainder==9);
 session_charge_animation(&s,1);assert(s.drain_remainder==0&&s.bonus==initial-101);
 s.bonus=1;session_charge_animation(&s,10);assert(s.over&&s.bonus==0);
 m=(Move){.points=999};assert(!session_swap(&s,0,1,&m)&&!m.points);
 assert(session_start(&s,0,42));session_charge_animation(&s,1000000);assert(!s.over&&!s.bonus&&!s.idle_ms);
 assert(session_score_after(100,50,3)==250);
 assert(session_score_after((uint64_t)-1-9,10,2)==(uint64_t)-1);
 assert(session_score_after(0,(uint64_t)-1,2)==(uint64_t)-1);
 assert(session_start(&s,0,42));s.game.score=(uint64_t)-1-1;s.level=2;assert(game_hint(&s.game,&a,&b));assert(session_swap(&s,a,b,&m)==1&&s.game.score==(uint64_t)-1);
 return 0;
}
