#include "cues.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
/* Link stubs so the decoder and cue table can be tested without ALSA. */
uint8_t *zip_read(Zip *z,const char *p,unsigned *n){(void)z;(void)p;(void)n;return 0;}
void logf_(const char *fmt,...){(void)fmt;}
int snd_play(const Sound *s,int v,int p,int l){(void)s;(void)v;(void)p;(void)l;return -1;}
void snd_stop_all(void){}
void snd_stop(int c){(void)c;}
int snd_on(void){return 0;}
int snd_music(const Sound *s,int v){(void)s;(void)v;return -1;}
int snd_music_file(const char *path,int vol,unsigned rate,unsigned channels){(void)path;(void)vol;(void)rate;(void)channels;return -1;}
void snd_set(int c,int v,int p){(void)c;(void)v;(void)p;}
int snd_active(int c){(void)c;return 0;}
int main(void){
 assert(!strcmp(cue_name(CUE_SET),"gotset"));
 assert(!strcmp(cue_name(CUE_GO),"go"));
 assert(!strcmp(cue_name(CUE_GAMEOVER),"gameover"));
 assert(cue_match(1,3)==CUE_SET);
 assert(cue_match(1,4)==CUE_SET_BIG);
 assert(cue_match(2,3)==CUE_COMBO2);
 assert(cue_match(3,5)==CUE_COMBO3_BIG);
 assert(cue_match(100,3)==CUE_COMBO6);
 assert(cue_match(100,8)==CUE_COMBO6_BIG);
 assert(!cue_name(CUE_COUNT));
 for(unsigned i=0;i<CUE_COUNT;i++)assert(cue_name((Cue)i));
 unsigned char wav[]={ 'R','I','F','F',40,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,2,0,0x22,0x56,0,0,0x88,0x58,1,0,4,0,16,0,'d','a','t','a',4,0,0,0,0,0x80,0xff,0x7f };
 Sound s={0};assert(wav_decode(wav,sizeof wav,&s));assert(s.len==1&&s.rate==22050&&s.channels==2&&!memcmp(s.data,wav+44,4));free((void *)s.data);
 assert(!wav_decode(wav,sizeof wav-1,&s));
 return 0;
}
