#include "gem_atlas.h"
#include <assert.h>
#include <stdio.h>
#include <unistd.h>
static uint32_t pixels[GEM_COUNT][GEM_PIXELS];
int main(void){
 const char *path="/tmp/q2-diamond-crush-test-gems.dct";
 FILE *f=fopen(path,"wb");assert(f);assert(fwrite("DCGEMS01",1,8,f)==8);
 const unsigned char rgba[]={0x11,0x22,0x33,0x80};
 for(unsigned i=0;i<GEM_COUNT*GEM_PIXELS;i++)assert(fwrite(rgba,1,4,f)==4);
 assert(!fclose(f));assert(gem_atlas_load(path,pixels));assert(pixels[6][783]==0x80112233u);
 assert(gem_atlas_blend(0x123456,0)==0x123456);assert(gem_atlas_blend(0,0xffff0000)==0xff0000);
 assert(gem_atlas_blend(0,0x80ffffff)==0x808080);
 f=fopen(path,"ab");assert(f);assert(fputc(1,f)!=EOF);assert(!fclose(f));assert(!gem_atlas_load(path,pixels));
 unlink(path);return 0;
}
