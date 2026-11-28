#include "pcm.h"
#include <assert.h>
int main(void){
 int l,r;const uint8_t s[]={0,128,255,127,0x34,0x12,0,0};
 pcm_frame(s,2,0,&l,&r);assert(l==-32768&&r==32767);
 pcm_frame(s,2,1,&l,&r);assert(l==0x1234&&r==0);
 pcm_frame(s,1,1,&l,&r);assert(l==32767&&r==32767);
 pcm_frame(s,0,0,&l,&r);assert(l==-32768&&r==-32768);
 pcm_frame(s,0,1,&l,&r);assert(l==0&&r==0);
 return 0;
}
