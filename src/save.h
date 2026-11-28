#ifndef DIAMOND_SAVE_H
#define DIAMOND_SAVE_H
#include "mode.h"
typedef struct { Session session; uint64_t best[2]; int active; int hints; unsigned effects, music; } Save;
int save_read(const char *path, Save *s);
int save_write(const char *path,const Save *s);
#endif
