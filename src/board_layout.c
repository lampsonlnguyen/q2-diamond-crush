#include "board_layout.h"
#include "gem_atlas.h"
#include <string.h>
void board_scene_render(uint32_t *dst,const uint8_t *scene,const uint32_t *pal,
                        const uint8_t *checker,const uint32_t *checkpal){
 memset(dst,0,GAME_W*GAME_H*sizeof *dst);
 for(unsigned y=0;y<GAME_AREA_H;y++)for(unsigned x=0;x<GAME_W;x++)
  dst[(GAME_TOP+y)*GAME_W+x]=pal[scene[(y*240/GAME_AREA_H)*320+x*320/GAME_W]];
 for(unsigned y=0;y<BOARD_SIDE;y++)for(unsigned x=0;x<BOARD_SIDE;x++){
  unsigned u=x*240/BOARD_SIDE,v=y*240/BOARD_SIDE;
  uint32_t c=checkpal[checker[v*240+u]]&0xffffffu;
  uint32_t *d=dst+(BOARD_Y+y)*GAME_W+BOARD_X+x;
  /* Preserve the source border; the original reference shows the
   * landscape through the interior squares. Exact opacity is unknown. */
  if(u<2||v<2||u>=238||v>=238)*d=c;
  else *d=gem_atlas_blend(*d,(BOARD_ALPHA<<24)|c);
 }
}
