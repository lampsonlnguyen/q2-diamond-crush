#include "ro.h"
#include <assert.h>
#include <stdint.h>
int main(void){
 uint8_t d[533]={0};d[1]=20;d[11]=1;d[13]=1;d[17]=8;
 d[20]=0;d[21]=0xf8;d[22]=0xe0;d[23]=7;d[24]=31;
 uint32_t p[256];unsigned w,h;const uint8_t *px;
 assert(ro_plane_bejeweled((Resource){d,sizeof d},&w,&h,p,&px));
 assert(w==1&&h==1&&px==d+532);
 assert(p[0]==0xffff0000u&&p[1]==0xff00ff00u&&p[2]==0xff0000ffu);
 assert(!ro_plane_bejeweled((Resource){d,sizeof d-1},&w,&h,p,&px));
 assert(!ro_plane_bejeweled((Resource){0,sizeof d},&w,&h,p,&px));
 return 0;
}
