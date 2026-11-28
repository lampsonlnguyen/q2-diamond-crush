#include "idle_redraw.h"
#include <assert.h>
int main(void){
 IdleRedraw s={0};
 assert(idle_redraw_due(&s,1000,1,100,0,0,0)==REDRAW_FULL);
 idle_redraw_record(&s,1000,100,0,0,1);
 assert(idle_redraw_due(&s,16000,1,100,0,0,0)==REDRAW_NONE);
 assert(idle_redraw_due(&s,16000,1,99,0,0,0)==REDRAW_METER);
 idle_redraw_record(&s,16000,99,0,0,0);
 assert(s.full_at==1000);
 assert(idle_redraw_due(&s,16000,1,99,1,0,0)==REDRAW_METER);
 assert(idle_redraw_due(&s,16000,1,99,0,0,1)==REDRAW_FULL);
 assert(idle_redraw_due(&s,100999,1,99,0,0,0)==REDRAW_NONE);
 assert(idle_redraw_due(&s,101000,1,99,0,0,0)==REDRAW_FULL);
 assert(idle_redraw_due(&s,101000,0,99,0,0,0)==REDRAW_NONE);
 assert(idle_redraw_due(&s,181000,0,99,0,0,0)==REDRAW_FULL);
 assert(idle_redraw_due(&s,16000,1,99,0,1,0)==REDRAW_FULL);
 idle_redraw_record(&s,16000,99,0,1,1);
 assert(idle_redraw_due(&s,48999,1,99,0,1,0)==REDRAW_NONE);
 assert(idle_redraw_due(&s,49000,1,99,0,1,0)==REDRAW_FULL);
 assert(idle_redraw_due(&s,17000,1,99,0,0,0)==REDRAW_FULL);
 return 0;
}
