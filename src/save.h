#ifndef DIAMOND_SAVE_H
#define DIAMOND_SAVE_H
#include "mode.h"
typedef struct { Session session; uint64_t best[2]; int active; int hints; unsigned effects, music; } Save;
enum { SAVE_NONE,SAVE_PRIMARY,SAVE_BACKUP };
enum { SAVE_WRITE_FAILED,SAVE_WRITE_OK,SAVE_WRITE_UNSYNCED };
/* Read the committed primary first; recover from backup only if invalid. */
int save_read(const char *path, Save *s);
int save_write(const char *path,const Save *s);
#endif
