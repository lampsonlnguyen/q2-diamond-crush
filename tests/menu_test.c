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
 assert(frame[y*375+x]==0xe8b85c);
 assert(memcmp(frame,plain,sizeof frame));
 for(int j=0;j<320;j++)for(int i=0;i<375;i++)
  if(j<menu_row_y(7,0)||j>=menu_row_y(7,0)+24)assert(frame[j*375+i]==plain[j*375+i]);
 menu_background(frame,0);
 assert(frame[62*375+187]!=frame[63*375+187]);
 memset(frame,0,sizeof frame);
 menu_button(frame,"Exit",8,7,1,1);
 assert(frame[(menu_row_y(8,7)+19)*375+MENU_CENTER]==0xe8b85c);
 assert(frame[(MENU_LAST_Y+1)*375+MENU_CENTER]==0);
 for(unsigned i=0;i<NOTICE_COUNT;i++){
  menu_resource_notice(frame,(ResourceNotice)i);
  assert(frame[160*375+2]!=0);
  assert(frame[55*375+28]==0x52649c);
  if(i){assert(memcmp(frame,plain,sizeof frame));}
  memcpy(plain,frame,sizeof frame);
 }
 assert(menu_text_width("MISSING GEM TEXTURES",1)<MENU_WIDTH);
 assert(menu_text_width("The game installation is incomplete.",0)<MENU_WIDTH);
 int rest=0;
 assert(wheel_config_load("/nonexistent/q2-config")==50);
 assert(menu_wheel(0,7,-28,&rest)==0&&rest==0);
 assert(menu_wheel(0,7,27,&rest)==0&&rest==432);
 assert(menu_wheel(0,7,1,&rest)==1&&rest==0);
 assert(menu_wheel(1,7,56,&rest)==3&&rest==0);
 assert(menu_wheel(3,7,20,&rest)==3&&rest==320);
 assert(menu_wheel(3,7,-10,&rest)==3&&rest==-160);
 assert(menu_wheel(3,7,-18,&rest)==2&&rest==0);
 assert(menu_wheel(2,7,2147483647,&rest)==6&&rest==0);
 assert(menu_wheel(6,7,(-2147483647-1),&rest)==0&&rest==0);
 assert(menu_wheel(0,0,28,&rest)==0&&rest==0);
 assert(wheel_steps(27,&rest)==0&&wheel_steps(1,&rest)==1);
 assert(wheel_steps(-56,&rest)==-2);
 assert(menu_move(0,7,-1)==0&&menu_move(6,7,1)==6);
 assert(menu_move(2,7,1)==3&&menu_move(3,7,-1)==2);

 return 0;
}
