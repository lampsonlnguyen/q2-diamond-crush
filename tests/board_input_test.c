#include "board_input.h"
#include "board_layout.h"
#include <assert.h>
int main(void){
 assert(board_neighbor(7,1,0)==64);assert(board_neighbor(8,-1,0)==64);
 assert(board_neighbor(0,0,-1)==64);assert(board_neighbor(63,0,1)==64);
 assert(board_neighbor(27,1,0)==28);assert(board_neighbor(27,0,-1)==19);
 assert(board_touch(100,40,100,40,30)==0);assert(board_touch(339,279,100,40,30)==63);
 assert(board_touch(340,279,100,40,30)==64);
 for(unsigned i=0;i<64;i++)assert(board_touch(BOARD_X+(int)(i%8)*BOARD_CELL+BOARD_CELL/2,BOARD_Y+(int)(i/8)*BOARD_CELL+BOARD_CELL/2,BOARD_X,BOARD_Y,BOARD_CELL)==i);
 assert(board_touch(BOARD_X+BOARD_SIDE,BOARD_Y,BOARD_X,BOARD_Y,BOARD_CELL)==64);
 assert(board_swipe(27,40,5,12)==28);assert(board_swipe(27,-2,-20,12)==19);
 assert(board_swipe(27,5,5,12)==64);assert(board_swipe(7,25,0,12)==64);
 return 0;
}
