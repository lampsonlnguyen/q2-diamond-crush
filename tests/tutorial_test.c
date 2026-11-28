#include "tutorial.h"
#include <assert.h>
#include <string.h>
int main(void){
 Session s;Tutorial t={0};unsigned a,b;Move m;
 assert(session_start(&s,1,99));session_tick(&s,1234);s.game.score=1234;s.level=4;
 Session old=s;
 assert(tutorial_begin(&t,&s));assert(!s.action&&s.game.score==0&&s.level==1&&t.stage==TUTORIAL_GUIDED);
 assert(!tutorial_begin(&t,&s));tutorial_record(&t,0);assert(t.stage==TUTORIAL_GUIDED);
 assert(game_hint(&s.game,&a,&b));assert(session_swap(&s,a,b,&m)==1);tutorial_record(&t,1);
 assert(t.stage==TUTORIAL_PRACTICE&&!s.over);
 assert(game_hint(&s.game,&a,&b));assert(session_swap(&s,a,b,&m)==1);tutorial_record(&t,1);
 assert(t.stage==TUTORIAL_DONE);tutorial_record(&t,1);assert(t.stage==TUTORIAL_DONE);
 tutorial_end(&t,&s);assert(t.stage==TUTORIAL_OFF);assert(!memcmp(&s,&old,sizeof s));
 tutorial_end(&t,&s);assert(!memcmp(&s,&old,sizeof s));
 assert(tutorial_begin(&t,&s));tutorial_end(&t,&s);assert(!memcmp(&s,&old,sizeof s));
 return 0;
}
