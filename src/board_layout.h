#ifndef DC_BOARD_LAYOUT_H
#define DC_BOARD_LAYOUT_H
#include <stdint.h>
/* Native iPod 320x240 game area fitted into the landscape Q2 screen.
 * The 240x240 board occupies the right three quarters of that area. */
enum { GAME_W=375,GAME_H=320, GAME_TOP=20,GAME_AREA_H=280,
 BOARD_X=94,BOARD_Y=GAME_TOP,BOARD_CELL=35,BOARD_SIDE=8*BOARD_CELL,
 BOARD_GEM_SIZE=33, HUD_CENTER=48, BOARD_ALPHA=112 };
void board_scene_render(uint32_t *,const uint8_t *,const uint32_t *,
                        const uint8_t *,const uint32_t *);
#endif
