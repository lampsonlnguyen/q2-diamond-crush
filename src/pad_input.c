#include "pad_input.h"
#include "ps.h"
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
/* Bounded token parser; no sscanf overflow, embedded NUL or trailing fields. */
static int space(char c){return c==' '||c=='\t'||c=='\r'||c=='\n';}
static int number(const char **p,const char *end,unsigned base,int signed_value,unsigned limit,int *out){
 if(*p==end||!space(**p))return 0;
 while(*p<end&&space(**p))++*p;
 int neg=0;
 if(signed_value&&*p<end&&**p=='-'){neg=1;++*p;}
 unsigned value=0,digits=0;
 while(*p<end){
  unsigned char c=(unsigned char)**p;
  unsigned d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:99;
  if(d>=base)break;
  if(d>limit||value>(limit-d)/base)return 0;
  value=value*base+d;digits++;++*p;
 }
 if(!digits)return 0;
 *out=neg?-(int)value:(int)value;return 1;
}
int pad_parse(const char *s,size_t n,PadReport *out){
 if(!s||!out||n<2||n>=96||s[0]!='p')return 0;
 const char *p=s+1,*end=s+n;int v[7];
 for(unsigned i=0;i<7;i++)
  if(!number(&p,end,i?10:16,i>0&&i<5,i==0?0x7fffu:i<5?32768u:1023u,&v[i])||
     (i>0&&i<5&&v[i]>32767))return 0;
 while(p<end&&space(*p))p++;
 if(p!=end)return 0;
 *out=(PadReport){(unsigned)v[0],v[1],v[2],v[3],v[4],v[5],v[6]};return 1;
}
enum { DIR_NONE,DIR_UP,DIR_DOWN,DIR_LEFT,DIR_RIGHT };
static int direction(const PadState *s,const PadReport *r){
 int x=!!(r->buttons&PAD_RIGHT)-!!(r->buttons&PAD_LEFT);
 int y=!!(r->buttons&PAD_DOWN)-!!(r->buttons&PAD_UP);
 if(r->buttons&(PAD_UP|PAD_DOWN|PAD_LEFT|PAD_RIGHT)){
  if(x)return x<0?DIR_LEFT:DIR_RIGHT;
  return y<0?DIR_UP:y>0?DIR_DOWN:DIR_NONE;
 }
 x=r->lx;y=r->ly;
 /* Retain an existing direction until it crosses the release threshold.
  * No time-driven repeats: Devices sends state changes, not a heartbeat. */
 if((s->direction==DIR_LEFT&&x<=-10000)||(s->direction==DIR_RIGHT&&x>=10000)||
    (s->direction==DIR_UP&&y<=-10000)||(s->direction==DIR_DOWN&&y>=10000))return s->direction;
 int ax=x<0?-x:x,ay=y<0?-y:y;
 if(ax<16000&&ay<16000)return DIR_NONE;
 return ax>=ay?(x<0?DIR_LEFT:DIR_RIGHT):(y<0?DIR_UP:DIR_DOWN);
}
int pad_event(PadState *s,const PadReport *r,PadEvent *e){
 unsigned pressed=r->buttons&~s->buttons;
 int dir=direction(s,r),changed=dir!=s->direction;
 s->buttons=r->buttons;s->direction=dir;
 /* Xbox is sent through the firmware input socket already. Never duplicate it. */
 if(pressed&(PAD_B|PAD_VIEW|PAD_MENU)){*e=(PadEvent){'k',1,K_RETURN,0};return 1;}
 if(pressed&PAD_A){*e=(PadEvent){'k',1,K_CENTRE,0};return 1;}
 if(changed&&dir){*e=(PadEvent){'p',dir==DIR_LEFT?-1:dir==DIR_RIGHT?1:0,dir==DIR_UP?-1:dir==DIR_DOWN?1:0,0};return 1;}
 return 0;
}
int pad_socket_open(const char *path){
 struct sockaddr_un a;
 memset(&a,0,sizeof a);a.sun_family=AF_UNIX;
 if(!path||strlen(path)>=sizeof a.sun_path)return -1;
 strcpy(a.sun_path,path);
 int fd=socket(AF_UNIX,SOCK_DGRAM|SOCK_CLOEXEC,0);
 if(fd<0)return -1;
 /* Do not unlink another game's listener (or an unrelated file). */
 if(bind(fd,(const struct sockaddr *)&a,sizeof a)){close(fd);return -1;}
 return fd;
}
void pad_socket_close(int fd,const char *path){
 if(fd>=0){close(fd);unlink(path);}
}
int pad_socket_event(int fd,PadState *s,PadEvent *e){
 if(fd<0)return 0;
 for(unsigned i=0;i<16;i++){
  char b[96];ssize_t n=recv(fd,b,sizeof b,MSG_DONTWAIT);
  if(n<=0)return 0;
  PadReport r;
  if(pad_parse(b,(size_t)n,&r)&&pad_event(s,&r,e))return 1;
 }
 return 0;
}
