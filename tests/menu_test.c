#include "menu.h"
#include <assert.h>
static uint32_t frame[375*320];
int main(void){
 assert(!menu_art_load("/nonexistent/diamond-menu"));
 assert(!menu_art(frame));
 menu_button(frame,"Start Classic Game",0,1,1);
 assert(frame[(MENU_TOP+11)*375+MENU_LEFT+10]!=0);
 assert(frame[(MENU_TOP-1)*375+187]==0);
 menu_button(frame,"Exit",7,0,1);
 assert(frame[(MENU_TOP+7*MENU_STEP+11)*375+187]!=0);
 return 0;
}
