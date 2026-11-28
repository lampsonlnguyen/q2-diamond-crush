#include "gem_atlas.h"
#include <stdio.h>
#include <string.h>
int gem_atlas_load(const char *path,uint32_t dst[GEM_COUNT][GEM_PIXELS]){
 FILE *f=fopen(path,"rb");if(!f)return 0;
 unsigned char magic[8],row[GEM_PIXELS*4];int ok=fread(magic,1,8,f)==8&&!memcmp(magic,"DCGEMS01",8);
 for(unsigned i=0;ok&&i<GEM_COUNT;i++){
  if(fread(row,1,sizeof row,f)!=sizeof row){ok=0;break;}
  unsigned visible=0;
  for(unsigned j=0;j<GEM_PIXELS;j++){const unsigned char *p=row+j*4;dst[i][j]=((uint32_t)p[3]<<24)|((uint32_t)p[0]<<16)|((uint32_t)p[1]<<8)|p[2];visible+=p[3]!=0;}
  if(!visible)ok=0;
 }
 if(ok)ok=fgetc(f)==EOF&&!ferror(f);
 fclose(f);return ok;
}
uint32_t gem_atlas_blend(uint32_t d,uint32_t c){
 unsigned a=c>>24,b=255-a;
 if(!a)return d;
 if(a==255)return c&0xffffffu;
 return ((((c>>16&255)*a+(d>>16&255)*b)/255)<<16)|((((c>>8&255)*a+(d>>8&255)*b)/255)<<8)|(((c&255)*a+(d&255)*b)/255);
}
