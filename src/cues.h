#ifndef DC_CUES_H
#define DC_CUES_H
#include "ps.h"
typedef enum {
 CUE_SELECT,CUE_SWAP,CUE_BAD,CUE_EXPLODE,CUE_LAND,
 CUE_COMBO2,CUE_COMBO3,CUE_COMBO4,CUE_COMBO5,CUE_COMBO6,
 CUE_EXCELLENT,CUE_WARNING,CUE_TIMEUP,CUE_NO_MOVES,CUE_GAMESTART,
 CUE_SET,CUE_SET_BIG,CUE_COMBO2_BIG,CUE_COMBO3_BIG,CUE_COMBO4_BIG,
 CUE_COMBO5_BIG,CUE_COMBO6_BIG,CUE_GO,CUE_GAMEOVER,CUE_COUNT
} Cue;
void cues_load(Zip *z);
unsigned cues_bytes(void);
void cue(Cue i);
void cue_volume(unsigned volume);
void cues_free(void);
int wav_decode(const uint8_t *,unsigned,Sound *);
const char *cue_name(Cue i);
Cue cue_match(unsigned chain,unsigned count);
#endif
