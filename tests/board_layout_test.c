#include "board_layout.h"
#include "gem_atlas.h"
#include <assert.h>
#include <string.h>
static uint32_t frame[GAME_W*GAME_H],pal[256],checkpal[256];
static uint8_t scene[320*240],checker[240*240];
int main(void){
 assert(BOARD_X+BOARD_SIDE<=GAME_W&&BOARD_Y+BOARD_SIDE==GAME_TOP+GAME_AREA_H);
 pal[0]=0xaa4400;checkpal[0]=0x000044;
 board_scene_render(frame,scene,pal,checker,checkpal);
 assert(frame[0]==0&&frame[(GAME_H-1)*GAME_W]==0);
 assert(frame[GAME_TOP*GAME_W]==pal[0]);
 assert(frame[BOARD_Y*GAME_W+BOARD_X]==checkpal[0]);
 assert(frame[(BOARD_Y+20)*GAME_W+BOARD_X+20]==gem_atlas_blend(pal[0],(BOARD_ALPHA<<24)|checkpal[0]));
 assert(frame[(BOARD_Y+20)*GAME_W+BOARD_X-1]==pal[0]);
 assert(frame[(BOARD_Y+BOARD_SIDE-1)*GAME_W+BOARD_X+BOARD_SIDE-1]==checkpal[0]);
 return 0;
}
