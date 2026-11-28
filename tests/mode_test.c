#include "mode.h"
#include <assert.h>
int main(void){
 Session s;unsigned a,b;Move m;
 assert(session_start(&s,0,42));session_tick(&s,60000);assert(!s.over&&s.bonus==0&&s.idle_ms==HINT_MS);
 assert(game_hint(&s.game,&a,&b));assert(session_swap(&s,a,b,&m)==1);assert(s.game.score>=10&&s.bonus>0&&s.idle_ms==0);
 assert(session_start(&s,1,42));assert(game_hint(&s.game,&a,&b));assert(session_swap(&s,a,b,&m)==1);if(s.game.score<100)assert(s.level==1);
 assert(session_start(&s,1,42));session_tick(&s,1000);assert(s.bonus<BONUS_MAX&&!s.over);
 session_tick(&s,100000);assert(s.over&&s.bonus==0);assert(session_swap(&s,0,1,&m)==0);
 Session a1,a2;assert(session_start(&a1,1,42));a2=a1;
 for(unsigned i=0;i<1001;i++)session_tick(&a1,1);
 session_tick(&a2,1001);assert(a1.bonus==a2.bonus&&a1.drain_remainder==a2.drain_remainder);
 return 0;
}
