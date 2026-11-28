#ifndef DIAMOND_GAME_H
#define DIAMOND_GAME_H
#include <stdint.h>
enum { BOARD_N=8, GEM_TYPES=7 };
typedef struct { uint8_t cell[64]; uint32_t rng; uint64_t score; } Game;
typedef struct { unsigned removed, cascades; uint64_t points; } Move;
uint64_t game_cascade_points(unsigned base,unsigned chain);
uint64_t game_score_add(uint64_t score,uint64_t points);
int game_init(Game *g,uint32_t seed);
int game_hint(const Game *g,unsigned *a,unsigned *b);
int game_swap(Game *g,unsigned a,unsigned b,Move *out);
unsigned game_matches(const Game *g,uint8_t mask[64],unsigned *base);
enum { ANIM_SWAP, ANIM_CLEAR, ANIM_FALL, ANIM_REJECT };
typedef void (*GameFrame)(const Game *, int phase, const uint8_t mask[64], const int8_t offset[64], unsigned a, unsigned b, void *);
int game_swap_frames(Game *,unsigned,unsigned,Move *,GameFrame,void *);
#endif
