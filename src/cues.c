/* Runtime IPG PCM conversion for the Zuma mono mixer. */
#include "cues.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
static Sound cues[CUE_COUNT];
static const char *const names[CUE_COUNT]={
 "selector","swap","bad","explode","gemongem","combo2","combo3","combo4","combo5","combo6",
 "excellent","warning","timeup","nomoremoves","gamestart",
 "gotset","gotsetbig","combo2big","combo3big","combo4big","combo5big","combo6big","go","gameover"
};
const char *cue_name(Cue i){return (unsigned)i<CUE_COUNT?names[i]:0;}
Cue cue_match(unsigned chain,unsigned count){
 if(chain<2)return count>=4?CUE_SET_BIG:CUE_SET;
 unsigned n=chain>6?6:chain;
 return (Cue)((count>=4?CUE_COMBO2_BIG:CUE_COMBO2)+n-2);
}
static unsigned u16(const uint8_t *p){return p[0]|(unsigned)p[1]<<8;}
static unsigned u32(const uint8_t *p){return u16(p)|u16(p+2)<<16;}
int wav_decode(const uint8_t *p,unsigned n,Sound *s){
 if(!p||!s||n<12||memcmp(p,"RIFF",4)||memcmp(p+8,"WAVE",4))return 0;
 unsigned declared=u32(p+4);if(declared<4||declared>n-8)return 0;n=declared+8;
 unsigned ch=0,rate=0,bits=0,format=0,bytes=0;const uint8_t *data=0;
 for(unsigned i=12;i<=n-8;){
  unsigned len=u32(p+i+4);if(len>n-i-8)return 0;
  const uint8_t *v=p+i+8;
  if(!memcmp(p+i,"fmt ",4)&&len>=16){format=u16(v);ch=u16(v+2);rate=u32(v+4);bits=u16(v+14);}
  if(!memcmp(p+i,"data",4)){data=v;bytes=len;}
  i+=8+len;if(len&1){if(i==n)break;i++;}
 }
 if(!data||format!=1||(ch!=1&&ch!=2)||bits!=16||rate<8000||rate>48000)return 0;
 if(bytes%(2*ch))return 0;
 unsigned frames=bytes/(2*ch);if(!frames||frames>rate*20)return 0;
 uint8_t *out=malloc(frames);if(!out)return 0;
 for(unsigned i=0;i<frames;i++){int a=(int)u16(data+i*ch*2);if(a>=32768)a-=65536;
 if(ch==2){int b=(int)u16(data+i*4+2);if(b>=32768)b-=65536;a=(a+b)/2;}
 out[i]=(uint8_t)((a+32768)/256);}
 *s=(Sound){out,frames,rate};return 1;
}
void cues_load(Zip *z){for(unsigned i=0;i<sizeof names/sizeof *names;i++){
 char path[64];snprintf(path,sizeof path,"audio/%s.wav",names[i]);unsigned n;uint8_t *p=zip_read(z,path,&n);
 if(p){if(!wav_decode(p,n,&cues[i]))logf_("Invalid original cue: %s",path);free(p);}else logf_("Missing original cue: %s",path);
}}
static unsigned effects=180;
void cue_volume(unsigned v){effects=v>256?256:v;}
void cue(Cue i){if((unsigned)i<CUE_COUNT&&cues[i].data&&effects)snd_play(&cues[i],(int)effects,0,0); }
void cues_free(void){snd_stop_all();for(unsigned i=0;i<sizeof cues/sizeof *cues;i++){free((void *)cues[i].data);cues[i]=(Sound){0};}}

/* Optional user-prepared unsigned mono PCM, one track resident at a time. */
static Sound music_track;
static int music_channel=-1;
static unsigned music_index=0;
void music_stop(void){
 if(music_channel>=0)snd_stop(music_channel);
 music_channel=-1;free((void *)music_track.data);music_track=(Sound){0};
}
int music_start(unsigned volume){
 music_stop();if(!volume||!snd_on())return 0;
 for(unsigned attempt=0;attempt<3;attempt++){
  char path[32];unsigned track=1+(music_index++%3);
  snprintf(path,sizeof path,"music/m%u.pcm",track);
  FILE *f=fopen(path,"rb");if(!f)continue;
  if(fseek(f,0,SEEK_END)){fclose(f);continue;}
  long n=ftell(f);
  if(n<=0||n>5*1024*1024||fseek(f,0,SEEK_SET)){fclose(f);continue;}
  uint8_t *p=malloc((unsigned)n);
  if(!p){fclose(f);return 0;}
  int ok=fread(p,1,(unsigned)n,f)==(unsigned)n;fclose(f);
  if(!ok){free(p);continue;}
  music_track=(Sound){p,(unsigned)n,22050};
  music_channel=snd_music(&music_track,(int)volume);
  if(music_channel>=0)return 1;
  music_stop();return 0;
 }
 return 0;
}

int music_tick(unsigned volume){return music_channel>=0&&!snd_active(music_channel)?music_start(volume):music_channel>=0;}
