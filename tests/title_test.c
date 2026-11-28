#include "title.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>
static uint32_t a[TITLE_W*TITLE_H],b[TITLE_W*TITLE_H];
int main(void){
 const char *path="/tmp/dc-title-test.dct";FILE *f=fopen(path,"wb");assert(f);
 assert(fwrite("DCTITLE1",1,8,f)==8);
 for(int i=0;i<TITLE_W*TITLE_H;i++){fputc(31,f);fputc(0,f);}
 for(int i=0;i<TITLE_GW*TITLE_GH;i++){fputc(255,f);fputc(0,f);fputc(0,f);fputc(255,f);}
 for(int i=0;i<TITLE_HW*TITLE_HH;i++){fputc(0,f);fputc(248,f);}
 assert(!fclose(f));assert(title_load(path));title_frame(a,0);title_frame(b,8);
 assert(a[0]==0xff0000ffu);assert(a[150*TITLE_W+160]==0xffff0000u);
 title_frame(b,4);assert(memcmp(a,b,sizeof a));title_header(a);assert(a[60]==0xffff0000u);
 title_unload();title_unload();memcpy(b,a,sizeof b);title_frame(a,1);assert(!memcmp(a,b,sizeof a));assert(title_load(path));
 f=fopen(path,"ab");assert(f);fputc(0,f);fclose(f);assert(!title_load(path));remove(path);return 0;
}
