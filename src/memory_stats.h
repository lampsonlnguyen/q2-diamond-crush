#ifndef DC_MEMORY_STATS_H
#define DC_MEMORY_STATS_H
#include <stdio.h>
/* Linux /proc/self/status readings in KiB; -1 when unavailable. */
typedef struct { long rss,peak,virtual_kb; } MemoryStats;
int memory_stats_read(FILE *,MemoryStats *);
void memory_log(const char *phase);
#endif
