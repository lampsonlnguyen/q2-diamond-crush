#include "pcm_stream.h"
#include <assert.h>
#include <stdio.h>
static PcmStream s;
int main(void){
 const char *path="/tmp/q2-diamond-crush-stream-test.raw";
 FILE *f=fopen(path,"wb");assert(f);
 for(unsigned i=0;i<20000;i++){
  unsigned char a[4]={(unsigned char)i,(unsigned char)(i>>8),0,128};
  assert(fwrite(a,1,4,f)==4);
 }
 assert(!fclose(f));assert(pcm_stream_open(&s,path,44100,2));assert(s.frames==20000);
 int l,r;
 for(unsigned i=0;i<20000;i++){
  assert(pcm_stream_frame(&s,i,&l,&r));assert(l==(int)i&&r==-32768);
 }
 assert(!pcm_stream_frame(&s,20000,&l,&r));assert(pcm_stream_frame(&s,8191,&l,&r)&&l==8191);
 pcm_stream_close(&s);pcm_stream_close(&s);assert(!pcm_stream_frame(&s,0,&l,&r));
 assert(pcm_stream_open(&s,path,22050,0));assert(pcm_stream_frame(&s,3,&l,&r)&&l==0&&r==0);
 pcm_stream_close(&s);assert(!pcm_stream_open(&s,path,44100,3));
 f=fopen(path,"ab");assert(f);assert(fputc(1,f)!=EOF);assert(!fclose(f));
 assert(!pcm_stream_open(&s,path,44100,2));remove(path);return 0;
}
