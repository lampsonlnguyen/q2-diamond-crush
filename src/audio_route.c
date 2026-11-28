#include "audio_route.h"
#include "card_controls.h"
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
enum { TAKE_US=3000000, OPEN_US=12000000, RETURN_US=3000000 };
void audio_route_want(AudioRoute *r,int game){
 game=!!game;if(r->want_game!=game){r->want_game=game;r->error=0;}
}
int audio_route_status(const AudioRoute *r){
 if(r->error)return AUDIO_ERROR;
 if(r->state==ROUTE_SYSTEM)return AUDIO_SYSTEM;
 if(r->state==ROUTE_GAME)return AUDIO_GAME;
 return AUDIO_SWITCHING;
}
void audio_route_tick(AudioRoute *r,const AudioRouteOps *op,void *ctx,uint64_t now){
 char device[32],arg[5];
 switch(r->state){
 case ROUTE_SYSTEM:
  if(r->want_game&&!r->error){
   if(op->request(ctx,1)){r->state=ROUTE_TAKE;r->deadline=now+TAKE_US;}
   else r->error=1;
  }
  break;
 case ROUTE_TAKE:
  if(!r->want_game||now>=r->deadline){
   if(r->want_game)r->error=1;
   r->state=ROUTE_RETURN;break;
  }
  if(op->reply(ctx,device,arg)==AUDIO_REPLY_READY){
   if(op->start(ctx,device,arg)){r->state=ROUTE_OPEN;r->deadline=now+OPEN_US;}
   else {r->error=1;r->state=ROUTE_CLOSE;}
  }
  break;
 case ROUTE_OPEN:{
  int status=op->status(ctx);
  if(!r->want_game||status<0||now>=r->deadline){
   if(r->want_game)r->error=1;
   r->state=ROUTE_CLOSE;
  }else if(status>0)r->state=ROUTE_GAME;
  break;
 }
 case ROUTE_GAME:
  if(!r->want_game||op->status(ctx)<0){if(r->want_game)r->error=1;r->state=ROUTE_CLOSE;}
  break;
 case ROUTE_CLOSE:
  if(op->stop(ctx))r->state=ROUTE_RETURN;
  break;
 case ROUTE_RETURN:
  if(op->request(ctx,0)){r->state=ROUTE_WAIT;r->deadline=now+RETURN_US;}
  else r->error=1; /* retry safely; no PCM is open */
  break;
 case ROUTE_WAIT:
  if(op->reply(ctx,device,arg)==AUDIO_REPLY_MISSING)r->state=ROUTE_SYSTEM;
  else if(now>=r->deadline)r->error=1;
  break;
 }
}
int audio_reply_parse(const char *line,char device[32],char arg[5]){
 if(!line||!device||!arg)return 0;
 char b[64];size_t n=strlen(line);if(!n||n>=sizeof b)return 0;
 memcpy(b,line,n+1);
 while(n&&(b[n-1]=='\n'||b[n-1]=='\r'))b[--n]=0;
 char *space=strchr(b,' ');char parsed[5]="";
 if(space){
  *space++=0;char msg[32];unsigned level;
  int z=snprintf(msg,sizeof msg,"v 0 %s",space);
  if(z<0||z>=(int)sizeof msg||!card_volume_parse(msg,&level,parsed))return 0;
 }
 const char *allowed;
 if(!strcmp(b,"plughw:0,0"))allowed="plughw:0,0";
 else if(!strcmp(b,"plug:bluealsa"))allowed="plug:bluealsa";
 else if(!strcmp(b,"usb"))allowed="usb";
 else return 0;
 strcpy(device,allowed);memcpy(arg,parsed,sizeof parsed);return 1;
}
static int write_atomic(const char *path,const char *value){
 char tmp[192];int n=snprintf(tmp,sizeof tmp,"%s.app-tmp",path);
 if(n<0||n>=(int)sizeof tmp)return 0;
 FILE *f=fopen(tmp,"wb");if(!f)return 0;
 int ok=fputs(value,f)>=0;if(fclose(f))ok=0;
 if(ok&&!rename(tmp,path))return 1;
 unlink(tmp);return 0;
}
int audio_request_write(const char *path,int game){return write_atomic(path,game?"game\n":"music\n");}
int audio_reply_read(const char *path,char device[32],char arg[5]){
 FILE *f=fopen(path,"rb");if(!f)return errno==ENOENT?AUDIO_REPLY_MISSING:AUDIO_REPLY_PENDING;
 char b[64];int ok=fgets(b,sizeof b,f)!=0&&fgetc(f)==EOF&&!ferror(f);fclose(f);
 return ok&&audio_reply_parse(b,device,arg)?AUDIO_REPLY_READY:AUDIO_REPLY_PENDING;
}
int audio_pref_read(const char *path){
 FILE *f=fopen(path,"rb");if(!f)return 0;
 char b[16];int ok=fgets(b,sizeof b,f)!=0&&fgetc(f)==EOF&&!ferror(f);fclose(f);
 return ok&&(!strcmp(b,"system\n")||!strcmp(b,"system"));
}
int audio_pref_write(const char *path,int system){return write_atomic(path,system?"system\n":"game\n");}
