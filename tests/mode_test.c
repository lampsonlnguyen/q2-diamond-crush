#include "mode.h"
#include <assert.h>
int main(void){
 Session s;unsigned a,b;Move m;
 assert(session_start(&s,0,42));session_tick(&s,60000);assert(!s.over&&s.bonus==0&&s.idle_ms==HINT_MS);
 assert(game_hint(&s.game,&a,&b));assert(session_swap(&s,a,b,&m)==1);assert(s.game.score>=10&&s.bonus>0&&s.idle_ms==0);
 assert(session_start(&s,1,42));session_tick(&s,1000);assert(s.bonus<BONUS_MAX&&!s.over);
 session_tick(&s,100000);assert(s.over&&s.bonus==0);assert(session_swap(&s,0,1,&m)==0);
 return 0;
}
