#include "audio_route.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
typedef struct {int requests,last,reply,started,status,closed,stops,fail_request;} Fake;
static int request(void *x,int game){Fake *f=x;if(!game)assert(!f->started||f->closed);f->requests++;f->last=game;return !f->fail_request;}
static int reply(void *x,char d[32],char a[5]){Fake *f=x;if(f->reply==AUDIO_REPLY_READY){strcpy(d,"usb");strcpy(a,"h40");}return f->reply;}
static int start(void *x,const char *d,const char *a){Fake *f=x;assert(!strcmp(d,"usb")&&!strcmp(a,"h40"));f->started++;f->closed=0;return 1;}
static int status(void *x){return ((Fake *)x)->status;}
static int stop(void *x){Fake *f=x;f->stops++;return f->closed;}
static const AudioRouteOps ops={request,reply,start,status,stop};
int main(void){
 char d[32],a[5];
 assert(audio_reply_parse("plughw:0,0\n",d,a)&&!strcmp(d,"plughw:0,0")&&!a[0]);
 assert(audio_reply_parse("plug:bluealsa 40\r\n",d,a)&&!strcmp(a,"40"));
 assert(audio_reply_parse("usb h100",d,a)&&!strcmp(a,"h100"));
 assert(!audio_reply_parse("game\n",d,a));assert(!audio_reply_parse("hw:9,9",d,a));assert(!audio_reply_parse("usb h101",d,a));
 assert(!audio_reply_parse("usb 40 extra",d,a));assert(!audio_reply_parse("usb ",d,a));
 AudioRoute r={0};Fake f={0};audio_route_tick(&r,&ops,&f,0);assert(!f.requests&&audio_route_status(&r)==AUDIO_SYSTEM);
 audio_route_want(&r,1);audio_route_tick(&r,&ops,&f,1);assert(r.state==ROUTE_TAKE&&f.requests==1&&f.last==1);
 f.reply=AUDIO_REPLY_PENDING;audio_route_tick(&r,&ops,&f,2);assert(!f.started);
 f.reply=AUDIO_REPLY_READY;audio_route_tick(&r,&ops,&f,3);assert(r.state==ROUTE_OPEN&&f.started==1);
 audio_route_tick(&r,&ops,&f,4);assert(r.state==ROUTE_OPEN);f.status=1;audio_route_tick(&r,&ops,&f,5);assert(audio_route_status(&r)==AUDIO_GAME);
 audio_route_want(&r,0);audio_route_tick(&r,&ops,&f,6);audio_route_tick(&r,&ops,&f,7);assert(r.state==ROUTE_CLOSE&&f.stops==1&&f.requests==1);
 f.closed=1;audio_route_tick(&r,&ops,&f,8);audio_route_tick(&r,&ops,&f,9);assert(r.state==ROUTE_WAIT&&f.last==0&&f.requests==2);
 audio_route_want(&r,1);audio_route_tick(&r,&ops,&f,10);assert(r.state==ROUTE_WAIT&&f.requests==2);
 f.reply=AUDIO_REPLY_MISSING;audio_route_tick(&r,&ops,&f,11);audio_route_tick(&r,&ops,&f,12);assert(r.state==ROUTE_TAKE&&f.requests==3);
 /* Cancel an in-flight request before opening even if a grant arrives. */
 audio_route_want(&r,0);f.reply=AUDIO_REPLY_READY;audio_route_tick(&r,&ops,&f,13);audio_route_tick(&r,&ops,&f,14);assert(f.started==1&&f.last==0);
 f.reply=AUDIO_REPLY_MISSING;audio_route_tick(&r,&ops,&f,15);assert(r.state==ROUTE_SYSTEM);
 /* Unsupported firmware: timeout cancels, never starts PCM, never loops takes. */
 r=(AudioRoute){0};f=(Fake){0};audio_route_want(&r,1);audio_route_tick(&r,&ops,&f,0);audio_route_tick(&r,&ops,&f,3000000);audio_route_tick(&r,&ops,&f,3000001);
 assert(r.state==ROUTE_WAIT&&r.error&&!f.started&&!f.last);audio_route_tick(&r,&ops,&f,3000002);audio_route_tick(&r,&ops,&f,3000003);assert(f.requests==2&&audio_route_status(&r)==AUDIO_ERROR);
 /* Device open failure and output loss both require confirmed close. */
 r=(AudioRoute){0};f=(Fake){0};audio_route_want(&r,1);audio_route_tick(&r,&ops,&f,0);
 f.reply=AUDIO_REPLY_READY;audio_route_tick(&r,&ops,&f,1);f.status=-1;audio_route_tick(&r,&ops,&f,2);
 assert(r.state==ROUTE_CLOSE&&r.error);audio_route_tick(&r,&ops,&f,3);assert(f.requests==1);
 f.closed=1;audio_route_tick(&r,&ops,&f,4);audio_route_tick(&r,&ops,&f,5);assert(f.last==0&&r.state==ROUTE_WAIT);
 f.reply=AUDIO_REPLY_MISSING;audio_route_tick(&r,&ops,&f,6);assert(r.state==ROUTE_SYSTEM&&r.error);
 audio_route_want(&r,0);assert(!r.error);audio_route_want(&r,1);audio_route_tick(&r,&ops,&f,7);
 f.reply=AUDIO_REPLY_READY;f.status=1;audio_route_tick(&r,&ops,&f,8);audio_route_tick(&r,&ops,&f,9);assert(r.state==ROUTE_GAME);
 f.status=-1;audio_route_tick(&r,&ops,&f,10);assert(r.state==ROUTE_CLOSE&&r.error);
 audio_route_tick(&r,&ops,&f,11);assert(r.state==ROUTE_CLOSE&&f.last==1);
 f.closed=1;audio_route_tick(&r,&ops,&f,12);audio_route_tick(&r,&ops,&f,13);assert(r.state==ROUTE_WAIT&&f.last==0);
 /* Repeated failed return must not retake or open another PCM. */
 r=(AudioRoute){.state=ROUTE_RETURN,.want_game=1};f=(Fake){.fail_request=1};
 audio_route_tick(&r,&ops,&f,0);audio_route_tick(&r,&ops,&f,1);assert(r.state==ROUTE_RETURN&&r.error&&!f.started&&!f.last);
 f.fail_request=0;audio_route_tick(&r,&ops,&f,2);assert(r.state==ROUTE_RETURN&&f.requests==1);
 audio_route_tick(&r,&ops,&f,500000);assert(r.state==ROUTE_WAIT);
 f.reply=AUDIO_REPLY_PENDING;audio_route_tick(&r,&ops,&f,4000000);assert(r.state==ROUTE_WAIT&&r.error&&!f.started);
 /* Late Bluetooth/USB grant overwrites the cancellation: no new PCM.
  * Return again at most every 500 ms, wait for actual removal, then retake. */
 r=(AudioRoute){0};f=(Fake){0};audio_route_want(&r,1);audio_route_tick(&r,&ops,&f,0);
 audio_route_want(&r,0);audio_route_tick(&r,&ops,&f,1);audio_route_tick(&r,&ops,&f,2);
 assert(r.state==ROUTE_WAIT&&f.requests==2&&!f.last);
 f.reply=AUDIO_REPLY_READY;audio_route_want(&r,1);
 audio_route_tick(&r,&ops,&f,100000);assert(f.requests==2&&!f.started);
 audio_route_tick(&r,&ops,&f,500002);assert(f.requests==3&&!f.last&&!f.started);
 audio_route_tick(&r,&ops,&f,500003);assert(f.requests==3);
 f.reply=AUDIO_REPLY_PENDING;audio_route_tick(&r,&ops,&f,1000002);assert(f.requests==3);
 f.reply=AUDIO_REPLY_MISSING;audio_route_tick(&r,&ops,&f,1000003);assert(r.state==ROUTE_SYSTEM);
 audio_route_tick(&r,&ops,&f,1000004);assert(r.state==ROUTE_TAKE&&f.last==1&&!f.started);
 /* Never guess USB card or mistake a descriptive line for a card. */
 unsigned card=99;
 assert(audio_usb_card(" 0 [Q2 ]: I2S - internal\n 3 [DAC ]: USB-Audio - external\n", &card)&&card==3);
 assert(!audio_usb_card(" 0 [Q2 ]: I2S - USB-Audio\n",&card));
 assert(!audio_usb_card(" 1 [A ]: USB-Audio - A\n 2 [B ]: USB-Audio - B\n",&card));
 assert(!audio_usb_card("--- no soundcards ---\n",&card));
 /* File transport and persisted preference, including malformed replies. */
 const char *path="/tmp/dc-audio-route-test";unlink(path);
 assert(audio_reply_read(path,d,a)==AUDIO_REPLY_MISSING);assert(!audio_pref_read(path));
 assert(audio_request_write(path,1)&&audio_reply_read(path,d,a)==AUDIO_REPLY_PENDING);
 FILE *file=fopen(path,"wb");assert(file&&fputs("usb h20\n",file)>=0&&!fclose(file));
 assert(audio_reply_read(path,d,a)==AUDIO_REPLY_READY&&!strcmp(a,"h20"));
 assert(audio_pref_write(path,1)&&audio_pref_read(path));assert(audio_pref_write(path,0)&&!audio_pref_read(path));unlink(path);
 return 0;
}
