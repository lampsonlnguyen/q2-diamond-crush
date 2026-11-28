#define _POSIX_C_SOURCE 200809L
#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
enum { OLD_SIZE=116, SIZE=120 };
static void put(uint8_t *p,uint64_t v,unsigned n){for(unsigned i=0;i<n;i++)p[i]=(uint8_t)(v>>(8*i));}
static uint64_t get(const uint8_t *p,unsigned n){uint64_t v=0;for(unsigned i=0;i<n;i++)v|=(uint64_t)p[i]<<(8*i);return v;}
static uint32_t checksum(const uint8_t *p,unsigned size){uint32_t h=2166136261u;for(unsigned i=0;i<size-4;i++)h=(h^p[i])*16777619u;return h;}
static int valid(const Save *s){
 if(s->effects>256||s->music>256)return 0;
 if(s->active<0||s->active>1||s->hints<0||s->hints>1)return 0;
 if(!s->active)return 1;
 const Session *g=&s->session;
 if(g->action<0||g->action>1||g->over||!g->game.rng||!g->level||g->level>100||g->drain_remainder>9||g->bonus>BONUS_MAX||g->idle_ms>HINT_MS||(g->action&&!g->bonus))return 0;
 for(unsigned i=0;i<64;i++)if(!g->game.cell[i]||g->game.cell[i]>GEM_TYPES)return 0;
 uint8_t mask[64];unsigned base;return !game_matches(&g->game,mask,&base)&&game_hint(&g->game,0,0);
}
int save_read(const char *path,Save *s){
 FILE *f=fopen(path,"rb");if(!f)return 0;
 uint8_t p[SIZE];unsigned n=(unsigned)fread(p,1,SIZE,f);int ok=fgetc(f)==EOF&&!ferror(f);fclose(f);
 if(!ok||(n!=OLD_SIZE&&n!=SIZE)||memcmp(p,n==SIZE?"DC02":"DC01",4)||get(p+n-4,4)!=checksum(p,n))return 0;
 Save t={0};t.active=p[4];t.hints=p[5];t.session.action=p[6];t.session.drain_remainder=p[7];
 t.session.level=(unsigned)get(p+8,4);t.session.bonus=(unsigned)get(p+12,4);t.session.idle_ms=(unsigned)get(p+16,4);
 t.session.game.rng=(uint32_t)get(p+20,4);t.session.game.score=get(p+24,8);
 memcpy(t.session.game.cell,p+32,64);t.best[0]=get(p+96,8);
 t.best[1]=get(p+104,8);t.effects=n==SIZE?(unsigned)get(p+112,2):192;t.music=n==SIZE?(unsigned)get(p+114,2):64;
 if(!valid(&t))return 0;
 *s=t;return 1;
}
int save_write(const char *path,const Save *s){
 if(!valid(s))return 0;
 uint8_t p[SIZE]={0};memcpy(p,"DC02",4);p[4]=s->active;p[5]=s->hints;p[6]=s->session.action;p[7]=(uint8_t)s->session.drain_remainder;
 put(p+8,s->session.level,4);put(p+12,s->session.bonus,4);put(p+16,s->session.idle_ms,4);
 put(p+20,s->session.game.rng,4);put(p+24,s->session.game.score,8);memcpy(p+32,s->session.game.cell,64);
 put(p+96,s->best[0],8);put(p+104,s->best[1],8);put(p+112,s->effects,2);put(p+114,s->music,2);put(p+116,checksum(p,SIZE),4);
 char tmp[512];int n=snprintf(tmp,sizeof tmp,"%s.tmp",path);if(n<0||(unsigned)n>=sizeof tmp)return 0;
 FILE *f=fopen(tmp,"wb");if(!f)return 0;
 int ok=fwrite(p,1,SIZE,f)==SIZE&&fflush(f)==0&&fsync(fileno(f))==0;
 if(fclose(f))ok=0;
 if(ok&&rename(tmp,path)==0)return 1;
 unlink(tmp);return 0;
}
