#include "ps.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
void logf_(const char *format,...){(void)format;}
int main(int argc,char **argv){
 if(argc!=3)return 3;
 Zip *z=zip_open(argv[1]);if(!z)return 1;
 unsigned size=123;uint8_t *p=zip_read(z,argv[2],&size);
 if(!p){zip_close(z);return size==0?2:3;}
 int ok=fwrite(p,1,size,stdout)==size;
 free(p);zip_close(z);return ok?0:3;
}
