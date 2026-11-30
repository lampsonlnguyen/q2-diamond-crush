#include "ps.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdarg.h>
#include <string.h>
int board_preview(unsigned seed,int action,int capture_move);
int board_menu_preview(unsigned page,unsigned selected,int active);
int board_notice_preview(unsigned notice);
static const char *output;
static int status=1,failed,capture_move;
static unsigned frames;
static uint64_t clock_us=1000000;
uint64_t now_us(void){return clock_us;}
void sleep_us(unsigned us){clock_us+=us;}
int quit_asked(void){return 0;}
int next_event(int *k,int *a,int *b,int *c){(void)k;(void)a;(void)b;(void)c;return 0;}
const char *app_dir(void){return ".";}
void logf_(const char *fmt,...){va_list a;va_start(a,fmt);vfprintf(stderr,fmt,a);va_end(a);fputc('\n',stderr);}
void message(const char *a,const char *b){fprintf(stderr,"%s: %s\n",a,b);}
static int write_frame(const uint32_t *frame,const char *path){
 FILE *f=fopen(path,"wb");if(!f)return 1;
 fprintf(f,"P6\n%d %d\n255\n",VIEW_W,VIEW_H);
 for(unsigned i=0;i<VIEW_W*VIEW_H;i++){fputc(frame[i]>>16&255,f);fputc(frame[i]>>8&255,f);fputc(frame[i]&255,f);}
 return fclose(f)!=0;
}
void present(const uint32_t *frame){
 if(capture_move){char path[4096];int n=snprintf(path,sizeof path,"%s.%04u.ppm",output,frames++);
  if(n<0||n>=(int)sizeof path||frames>4096||write_frame(frame,path))failed=1;
 }
 status=write_frame(frame,output);
 if(status)failed=1;
}
void present_region(const uint32_t *frame,unsigned x0,unsigned y0,unsigned x1,unsigned y1){(void)x0;(void)y0;(void)x1;(void)y1;present(frame);}
int platform_volume(void){return -1;}
int platform_volume_request(unsigned level){(void)level;return 0;}
int platform_dim(void){return 0;}
int platform_dim_set(int dim){(void)dim;return 0;}
int platform_audio_select(int system){(void)system;return 1;}
int platform_audio_poll(void){return AUDIO_SYSTEM;}
int platform_audio_state(void){return AUDIO_SYSTEM;}
int snd_on(void){return 0;}
int snd_play(const Sound *s,int v,int p,int l){(void)s;(void)v;(void)p;(void)l;return -1;}
void snd_stop_all(void){}
void snd_stop(int c){(void)c;}
int snd_music(const Sound *s,int v){(void)s;(void)v;return -1;}
int snd_music_file(const char *path,int vol,unsigned rate,unsigned channels){(void)path;(void)vol;(void)rate;(void)channels;return -1;}
void snd_set(int c,int v,int p){(void)c;(void)v;(void)p;}
int snd_active(int c){(void)c;return 0;}
int main(int argc,char **argv){
 if(argc==4&&!strcmp(argv[1],"--notice")&&argv[2][0]=='/'){
  output=argv[2];return board_notice_preview((unsigned)strtoul(argv[3],0,10))?(status||failed):1;
 }
 if(argc==6&&!strcmp(argv[1],"--menu")&&argv[2][0]=='/'){
  output=argv[2];return board_menu_preview((unsigned)strtoul(argv[3],0,10),(unsigned)strtoul(argv[4],0,10),!!atoi(argv[5]))?(status||failed):1;
 }
 if((argc!=5&&argc!=6)||(argc==6&&strcmp(argv[5],"--move"))||argv[2][0]!='/'||chdir(argv[1])){
  fprintf(stderr,"Usage: %s CARD_DIR /absolute/output.ppm SEED ACTION_0_OR_1 [--move]\n",argv[0]);return 1;
 }
 output=argv[2];capture_move=argc==6;
 return board_preview((unsigned)strtoul(argv[3],0,10),atoi(argv[4]),capture_move)?(status||failed):1;
}
