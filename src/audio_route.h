#ifndef DC_AUDIO_ROUTE_H
#define DC_AUDIO_ROUTE_H
#include <stdint.h>
enum { ROUTE_SYSTEM,ROUTE_TAKE,ROUTE_OPEN,ROUTE_GAME,ROUTE_CLOSE,ROUTE_RETURN,ROUTE_WAIT };
enum { AUDIO_SYSTEM,AUDIO_SWITCHING,AUDIO_GAME,AUDIO_ERROR };
enum { AUDIO_REPLY_MISSING,AUDIO_REPLY_PENDING,AUDIO_REPLY_READY };
typedef struct { int state,want_game,error; uint64_t deadline,retry_at; } AudioRoute;
typedef struct {
 int (*request)(void *,int); /* game=1, music=0; successful atomic write */
 int (*reply)(void *,char device[32],char arg[5]);
 int (*start)(void *,const char *,const char *);
 int (*status)(void *); /* -1 failed, 0 opening, 1 PCM opened */
 int (*stop)(void *); /* 1 ONLY after the PCM and mixer are closed */
} AudioRouteOps;
void audio_route_want(AudioRoute *,int);
void audio_route_tick(AudioRoute *,const AudioRouteOps *,void *,uint64_t);
int audio_route_status(const AudioRoute *);
/* Resolve exactly one USB-Audio card; never guess card 1. */
int audio_usb_card(const char *cards,unsigned *card);
int audio_reply_parse(const char *,char device[32],char arg[5]);
int audio_request_write(const char *,int);
int audio_reply_read(const char *,char device[32],char arg[5]);
int audio_pref_read(const char *);
int audio_pref_write(const char *,int system);
#endif
