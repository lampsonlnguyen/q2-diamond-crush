#include "menu.h"
#include <assert.h>
#include <string.h>
static uint32_t frame[375*320],plain[375*320];
int main(void){
 assert(!menu_art_load("/nonexistent/diamond-menu"));
 assert(!menu_art(frame));
 assert(menu_row_y(0,0)<0&&menu_row_y(9,0)<0&&menu_row_y(7,7)<0);
 for(unsigned count=1;count<=MENU_MAX_ROWS;count++){
  int first=menu_row_y(count,0),last=menu_row_y(count,count-1);
  assert(first>=MENU_FIRST_Y&&last+MENU_ROW_H<=MENU_LAST_Y);
  assert(menu_hit(count,MENU_CENTER,first-1)==-1);
  for(unsigned row=0;row<count;row++){
   int y=menu_row_y(count,row);
   assert(menu_hit(count,MENU_CENTER,y)==(int)row);
   assert(menu_hit(count,MENU_CENTER,y+MENU_ROW_H-1)==(int)row);
   assert(menu_hit(count,MENU_CENTER,y+MENU_ROW_H)==-1);
   assert(menu_hit(count,MENU_LEFT-1,y)==-1);
   assert(menu_hit(count,MENU_LEFT+MENU_WIDTH,y)==-1);
  }
 }
 assert(menu_text_width("Start Classic Game",1)==menu_text_width("START CLASSIC GAME",0));
 assert(menu_text_width("SET EFFECTS VOLUME: 100%",1)<MENU_WIDTH);
 assert(menu_text_width("AUDIO SOURCE: SYSTEM",1)<MENU_WIDTH);
 menu_button(frame,"Start Classic Game",7,0,1,1);
 menu_button(plain,"START CLASSIC GAME",7,0,0,1);
 int y=menu_row_y(7,0)+19,w=menu_text_width("Start Classic Game",1),x=MENU_CENTER-w/2;
 for(int j=0;j<320;j++)for(int i=0;i<375;i++){
  unsigned at=j*375+i;
  if(j==y&&i>=x&&i<x+w){assert(frame[at]==0xffffff);assert(plain[at]==0);}
  else assert(frame[at]==plain[at]);
 }
 memset(frame,0,sizeof frame);
 menu_button(frame,"Exit",8,7,1,1);
 assert(frame[(menu_row_y(8,7)+19)*375+MENU_CENTER]==0xffffff);
 assert(frame[(MENU_LAST_Y+1)*375+MENU_CENTER]==0);
 return 0;
}
