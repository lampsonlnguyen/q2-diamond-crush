#include "title.h"
#include <stdio.h>
#include <stdlib.h>
static uint32_t frame[TITLE_W*TITLE_H];
int main(int argc,char **argv){
 if(argc!=4||!title_load(argv[1]))return 1;
 title_frame(frame,(unsigned)atoi(argv[2]));
 FILE *f=fopen(argv[3],"wb");if(!f)return 1;
 fprintf(f,"P6\n%d %d\n255\n",TITLE_W,TITLE_H);
 for(unsigned i=0;i<TITLE_W*TITLE_H;i++){fputc(frame[i]>>16&255,f);fputc(frame[i]>>8&255,f);fputc(frame[i]&255,f);}
 return fclose(f)!=0;
}
