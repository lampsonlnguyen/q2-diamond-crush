#include "ro.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
int main(int argc,char **argv){
 if(argc!=4){fprintf(stderr,"usage: %s bank.ro plane-id output.ppm\n",argv[0]);return 1;}
 FILE *f=fopen(argv[1],"rb");if(!f)return 1;
 if(fseek(f,0,SEEK_END)){fclose(f);return 1;}
 long n=ftell(f);if(n<=0||n>16777216||fseek(f,0,SEEK_SET)){fclose(f);return 1;}
 uint8_t *d=malloc((size_t)n);if(!d){fclose(f);return 1;}
 if(fread(d,1,(size_t)n,f)!=(size_t)n){fclose(f);free(d);return 1;}fclose(f);
 Resource r;unsigned w,h;uint32_t pal[256];const uint8_t *px;
 if(!ro_get(d,(unsigned)n,"aPLN",(unsigned)strtoul(argv[2],0,10),&r)||!ro_plane_bejeweled(r,&w,&h,pal,&px)){free(d);return 1;}
 f=fopen(argv[3],"wb");if(!f){free(d);return 1;}
 fprintf(f,"P6\n%u %u\n255\n",w,h);
 for(unsigned i=0;i<w*h;i++){uint32_t c=pal[px[i]];fputc((c>>16)&255,f);fputc((c>>8)&255,f);fputc(c&255,f);}
 int ok=!ferror(f);if(fclose(f))ok=0;free(d);return !ok;
}
