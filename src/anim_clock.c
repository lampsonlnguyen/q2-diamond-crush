#include "anim_clock.h"
unsigned anim_frame_at(uint64_t elapsed,unsigned interval,unsigned steps){
 if(!interval)return steps;
 uint64_t p=elapsed/interval;
 return p>=steps?steps:(unsigned)p;
}
unsigned anim_wait_until(uint64_t elapsed,unsigned interval,unsigned next){
 uint64_t due=(uint64_t)interval*next;
 if(elapsed>=due)return 0;
 uint64_t remaining=due-elapsed;
 return remaining>0xffffffffu?0xffffffffu:(unsigned)remaining;
}
