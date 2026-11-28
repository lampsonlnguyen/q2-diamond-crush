#ifndef DIAMOND_MODE_H
#define DIAMOND_MODE_H
#include "game.h"
enum { BONUS_MAX=10000, ACTION_START=7500, HINT_MS=5000 };
typedef struct { Game game; unsigned level,bonus,idle_ms,drain_remainder; int action,over; } Session;
int session_start(Session *s,int action,uint32_t seed);
void session_tick(Session *s,unsigned ms);
int session_swap(Session *s,unsigned a,unsigned b,Move *m);
int session_swap_frames(Session *,unsigned,unsigned,Move *,GameFrame,void *);
#endif
