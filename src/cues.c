/* Runtime IPG PCM conversion for the Zuma mono mixer. */
#include "ps.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
static Sound cues[15];
static const char *names[]={"selector","swap","bad","explode","gemongem","combo2","combo3","combo4","combo5","combo6","excellent","warning","timeup","nomoremoves","gamestart"};
static unsigned u16(const uint8_t *p){return p[0]|(unsigned)p[1]<<8;}
static unsigned u32(const uint8_t *p){return u16(p)|u16(p+2)<<16;}
int wav_decode(const uint8_t *p,unsigned n,Sound *s){
 if(n<12||memcmp(p,"RIFF",4)||memcmp(p+8,"WAVE",4))return 0;
 unsigned ch=0,rate=0,bits=0,format=0,bytes=0;const uint8_t *data=0;
 for(unsigned i=12;i<=n-8;){
  unsigned len=u32(p+i+4);if(len>n-i-8)return 0;
  const uint8_t *v=p+i+8;
  if(!memcmp(p+i,"fmt ",4)&&len>=16){format=u16(v);ch=u16(v+2);rate=u32(v+4);bits=u16(v+14);}
  if(!memcmp(p+i,"data",4)){data=v;bytes=len;}
  i+=8+len;if(len&1){if(i==n)break;i++;}
 }
 if(!data||format!=1||(ch!=1&&ch!=2)||bits!=16||rate<8000||rate>48000)return 0;
 unsigned frames=bytes/(2*ch);if(!frames||frames>rate*20)return 0;
 uint8_t *out=malloc(frames);if(!out)return 0;
 for(unsigned i=0;i<frames;i++){int a=(int)u16(data+i*ch*2);if(a>=32768)a-=65536;
 if(ch==2){int b=(int)u16(data+i*4+2);if(b>=32768)b-=65536;a=(a+b)/2;}
 out[i]=(uint8_t)((a+32768)/256);}
 *s=(Sound){out,frames,rate};return 1;
}
void cues_load(Zip *z){for(unsigned i=0;i<sizeof names/sizeof *names;i++){
 char path[64];snprintf(path,sizeof path,"audio/%s.wav",names[i]);unsigned n;uint8_t *p=zip_read(z,path,&n);
 if(p){wav_decode(p,n,&cues[i]);free(p);}
}}
static unsigned effects=180;
void cue_volume(unsigned v){effects=v>256?256:v;}
void cue(unsigned i){if(i<sizeof cues/sizeof *cues)snd_play(&cues[i],(int)effects,0,0);}
void cues_free(void){snd_stop_all();for(unsigned i=0;i<sizeof cues/sizeof *cues;i++){free((void *)cues[i].data);cues[i]=(Sound){0};}}
