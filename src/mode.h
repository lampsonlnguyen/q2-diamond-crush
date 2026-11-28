#ifndef DIAMOND_MODE_H
#define DIAMOND_MODE_H
#include "game.h"
enum { BONUS_MAX=10000, ACTION_START=7500, HINT_MS=5000 };
typedef struct { Game game; unsigned level,bonus,idle_ms,drain_remainder; int action,over; } Session;
int session_start(Session *s,int action,uint32_t seed);
void session_tick(Session *s,unsigned ms);
/* Charge active swap animation time without advancing the idle hint clock. */
void session_charge_animation(Session *s,unsigned ms);
uint64_t session_score_after(uint64_t start,uint64_t base_points,unsigned level);
int session_swap(Session *s,unsigned a,unsigned b,Move *m);
int session_swap_frames(Session *,unsigned,unsigned,Move *,GameFrame,void *);
#endif
