#include "anim_clock.h"
#include <assert.h>
int main(void){
 assert(anim_frame_at(0,16000,10)==0);
 assert(anim_frame_at(15999,16000,10)==0);
 assert(anim_frame_at(16000,16000,10)==1);
 assert(anim_frame_at(71000,16000,10)==4);
 assert(anim_frame_at(160000,16000,10)==10);
 assert(anim_frame_at(UINT64_MAX,16000,10)==10);
 assert(anim_wait_until(71000,16000,5)==9000);
 assert(anim_wait_until(80000,16000,5)==0);
 assert(anim_wait_until(175999,16000,11)==1);
 /* A 40ms renderer drops intermediate frames rather than extending a move. */
 unsigned previous=0,frames=1;
 for(uint64_t elapsed=40000;previous<10;elapsed+=40000){
  unsigned next=anim_frame_at(elapsed,16000,10);
  assert(next>previous);previous=next;frames++;
 }
 assert(frames==5);
 return 0;
}
