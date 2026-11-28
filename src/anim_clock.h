#ifndef DC_ANIM_CLOCK_H
#define DC_ANIM_CLOCK_H
#include <stdint.h>
/* Frame positions are derived from a monotonic clock, not render count. */
unsigned anim_frame_at(uint64_t elapsed,unsigned interval,unsigned steps);
unsigned anim_wait_until(uint64_t elapsed,unsigned interval,unsigned next);
#endif
