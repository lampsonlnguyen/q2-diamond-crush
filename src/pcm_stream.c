#include "pcm_stream.h"
#include "pcm.h"
void pcm_stream_close(PcmStream *s){
 if(s->file)fclose(s->file);
 s->file=0;s->frames=s->rate=s->channels=s->first=s->count=0;
}
int pcm_stream_open(PcmStream *s,const char *path,unsigned rate,unsigned channels){
 pcm_stream_close(s);
 if(!rate||rate>48000||channels>2)return 0;
 FILE *f=fopen(path,"rb");if(!f)return 0;
 unsigned stride=channels?channels*2:1;
 if(fseek(f,0,SEEK_END)){fclose(f);return 0;}
 long bytes=ftell(f);
 if(bytes<=0||bytes>PCM_STREAM_MAX||bytes%stride||fseek(f,0,SEEK_SET)){fclose(f);return 0;}
 s->file=f;s->frames=(unsigned)bytes/stride;s->rate=rate;s->channels=channels;
 return 1;
}
int pcm_stream_frame(PcmStream *s,unsigned frame,int *l,int *r){
 if(!s->file||frame>=s->frames)return 0;
 unsigned stride=s->channels?s->channels*2:1;
 if(frame<s->first||frame-s->first>=s->count){
  unsigned n=s->frames-frame,cap=PCM_STREAM_BYTES/stride;
  if(n>cap)n=cap;
  if(fseek(s->file,(long)frame*stride,SEEK_SET)||fread(s->buffer,stride,n,s->file)!=n)return 0;
  s->first=frame;s->count=n;
 }
 pcm_frame(s->buffer,s->channels,frame-s->first,l,r);return 1;
}
