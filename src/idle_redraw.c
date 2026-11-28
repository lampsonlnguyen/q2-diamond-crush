#include "idle_redraw.h"
int idle_redraw_due(const IdleRedraw *s,uint64_t now,int action,unsigned height,int warning,int gain,int dirty){
 if(dirty||!s->valid||now<s->full_at||s->gain!=gain)return REDRAW_FULL;
 /* Gain animation and its removal retain full-frame cadence. Idle sparkle
  * cadence is independent of subpixel Action meter drain. */
 uint64_t interval=gain?33000u:action?100000u:180000u;
 if(now-s->full_at>=interval)return REDRAW_FULL;
 if(s->height!=height||s->warning!=warning)return REDRAW_METER;
 return REDRAW_NONE;
}
void idle_redraw_record(IdleRedraw *s,uint64_t now,unsigned height,int warning,int gain,int full){
 if(full)s->full_at=now;
 s->height=height;s->warning=warning;s->gain=gain;s->valid=1;
}
