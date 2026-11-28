#include "board_input.h"
unsigned board_neighbor(unsigned cell,int dx,int dy){
 if(cell>=64||dx< -1||dx>1||dy< -1||dy>1||(dx&&dy))return 64;
 int x=(int)(cell%8)+dx,y=(int)(cell/8)+dy;
 return x<0||x>=8||y<0||y>=8?64:(unsigned)(y*8+x);
}
unsigned board_touch(int x,int y,int bx,int by,int size){
 if(size<=0||x<bx||y<by||x>=bx+size*8||y>=by+size*8)return 64;
 return (unsigned)((y-by)/size*8+(x-bx)/size);
}
unsigned board_swipe(unsigned origin,int dx,int dy,int threshold){
 int ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
 if(threshold<=0||(ax<threshold&&ay<threshold))return 64;
 return ax>=ay?board_neighbor(origin,dx<0?-1:1,0):board_neighbor(origin,0,dy<0?-1:1);
}
