#ifndef DC_IDLE_REDRAW_H
#define DC_IDLE_REDRAW_H
#include <stdint.h>
typedef struct {
 uint64_t full_at;
 unsigned height;
 int warning,gain,valid;
} IdleRedraw;
enum { REDRAW_NONE,REDRAW_METER,REDRAW_FULL };
/* Only use for a visible, live board. Explicit input/state changes force full. */
int idle_redraw_due(const IdleRedraw *,uint64_t now,int action,unsigned height,int warning,int gain,int dirty);
void idle_redraw_record(IdleRedraw *,uint64_t now,unsigned height,int warning,int gain,int full);
#endif
