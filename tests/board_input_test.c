#include "board_input.h"
#include <assert.h>
int main(void){
 assert(board_neighbor(7,1,0)==64);assert(board_neighbor(8,-1,0)==64);
 assert(board_neighbor(0,0,-1)==64);assert(board_neighbor(63,0,1)==64);
 assert(board_neighbor(27,1,0)==28);assert(board_neighbor(27,0,-1)==19);
 assert(board_touch(100,40,100,40,30)==0);assert(board_touch(339,279,100,40,30)==63);
 assert(board_touch(340,279,100,40,30)==64);
 assert(board_swipe(27,40,5,12)==28);assert(board_swipe(27,-2,-20,12)==19);
 assert(board_swipe(27,5,5,12)==64);assert(board_swipe(7,25,0,12)==64);
 return 0;
}
