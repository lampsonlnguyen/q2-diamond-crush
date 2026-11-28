#include "ps.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdarg.h>
int board_preview(unsigned seed,int action);
static const char *output;
static int status=1;
uint64_t now_us(void){return 1000000;}
void sleep_us(unsigned us){(void)us;}
int quit_asked(void){return 0;}
int next_event(int *k,int *a,int *b,int *c){(void)k;(void)a;(void)b;(void)c;return 0;}
const char *app_dir(void){return ".";}
void logf_(const char *fmt,...){va_list a;va_start(a,fmt);vfprintf(stderr,fmt,a);va_end(a);fputc('\n',stderr);}
void message(const char *a,const char *b){fprintf(stderr,"%s: %s\n",a,b);}
void present(const uint32_t *frame){
 FILE *f=fopen(output,"wb");if(!f)return;
 fprintf(f,"P6\n%d %d\n255\n",VIEW_W,VIEW_H);
 for(unsigned i=0;i<VIEW_W*VIEW_H;i++){fputc(frame[i]>>16&255,f);fputc(frame[i]>>8&255,f);fputc(frame[i]&255,f);}
 status=fclose(f)!=0;
}
int snd_on(void){return 0;}
int snd_play(const Sound *s,int v,int p,int l){(void)s;(void)v;(void)p;(void)l;return -1;}
void snd_stop_all(void){}
void snd_stop(int c){(void)c;}
int snd_music(const Sound *s,int v){(void)s;(void)v;return -1;}
int snd_music_file(const char *path,int vol,unsigned rate,unsigned channels){(void)path;(void)vol;(void)rate;(void)channels;return -1;}
void snd_set(int c,int v,int p){(void)c;(void)v;(void)p;}
int snd_active(int c){(void)c;return 0;}
int main(int argc,char **argv){
 if(argc!=5||argv[2][0]!='/'||chdir(argv[1])){
  fprintf(stderr,"Usage: %s CARD_DIR /absolute/output.ppm SEED ACTION_0_OR_1\n",argv[0]);return 1;
 }
 output=argv[2];return board_preview((unsigned)strtoul(argv[3],0,10),atoi(argv[4]))?status:1;
}
