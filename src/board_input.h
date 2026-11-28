#ifndef DC_INPUT_H
#define DC_INPUT_H
/* 8x8 board; return 64 for off-board positions. */
unsigned board_neighbor(unsigned cell,int dx,int dy);
unsigned board_touch(int x,int y,int bx,int by,int size);
unsigned board_swipe(unsigned origin,int dx,int dy,int threshold);
#endif
