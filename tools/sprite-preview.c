/* Host-only RGBA PAM export using the production RO decoder. */
#include "ro.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int id(const char *s,unsigned *n){
 char *end;unsigned long v=strtoul(s,&end,10);
 if(!*s||*end||v>65535)return 0;
 *n=(unsigned)v;return 1;
}
int main(int argc,char **argv){
 unsigned bank,graphic,w,h;
 if(argc!=6||!id(argv[2],&bank)||!id(argv[3],&graphic)||(strcmp(argv[4],"be")&&strcmp(argv[4],"le")))return 2;
 FILE *f=fopen(argv[1],"rb");if(!f)return 1;
 if(fseek(f,0,SEEK_END)){fclose(f);return 1;}
 long n=ftell(f);
 if(n<78||n>8*1024*1024||fseek(f,0,SEEK_SET)){fclose(f);return 1;}
 uint8_t *d=malloc((size_t)n);uint32_t *out=malloc(1024u*1024u*sizeof *out);
 if(!d||!out){free(d);free(out);fclose(f);return 1;}
 int ok=fread(d,1,(size_t)n,f)==(size_t)n;
 fclose(f);Resource r;
 if(ok)ok=ro_get(d,(unsigned)n,"aBST",bank,&r);
 if(ok)ok=(!strcmp(argv[4],"le")?ro_sprite_menu:ro_sprite)(r,graphic,out,1024u*1024u,&w,&h);
 if(ok){
  f=fopen(argv[5],"wb");
  if(!f)ok=0;
  else{
   fprintf(f,"P7\nWIDTH %u\nHEIGHT %u\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGB_ALPHA\nENDHDR\n",w,h);
   for(unsigned i=0;i<w*h;i++){
    uint32_t c=out[i];unsigned char p[4]={(unsigned char)(c>>16),(unsigned char)(c>>8),(unsigned char)c,(unsigned char)(c>>24)};
    if(fwrite(p,1,4,f)!=4){ok=0;break;}
   }
   if(fclose(f))ok=0;
  }
 }
 free(out);free(d);return !ok;
}
