#include "hud.h"
#include "board_layout.h"
#include "mode.h"
#include <assert.h>
static uint32_t frame[375*320];
int main(void){
 assert(hud_meter_step(0,10000,100)==1200);
 assert(hud_meter_step(10000,0,100)==8800);
 assert(hud_meter_step(100,110,100)==110);
 assert(hud_meter_step(100,90,100)==90);
 assert(hud_meter_step(0,20000,2000)==BONUS_MAX);
 hud_frame(frame,0,0);uint32_t empty=frame[200*375+HUD_CENTER];
 hud_frame(frame,BONUS_MAX,0);uint32_t full=frame[200*375+HUD_CENTER];assert(full!=empty);
 hud_frame(frame,BONUS_MAX,1);assert(frame[200*375+HUD_CENTER]!=full);
 for(int y=0;y<320;y++)for(int x=BOARD_X;x<375;x++)assert(frame[y*375+x]==0);
 return 0;
}
