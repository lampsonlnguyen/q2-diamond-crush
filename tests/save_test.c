#define _POSIX_C_SOURCE 200809L
#include "save.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
static void bytes(const char *path,unsigned char *buf,unsigned n){
 FILE *f=fopen(path,"rb");assert(f&&fread(buf,1,n,f)==n&&fgetc(f)==EOF);assert(!fclose(f));
}
static void put(const char *path,const unsigned char *buf,unsigned n){
 FILE *f=fopen(path,"wb");assert(f&&fwrite(buf,1,n,f)==n);assert(!fclose(f));
}
static void corrupt(const char *path){
 FILE *f=fopen(path,"r+b");assert(f&&fputc('X',f)!=EOF);assert(!fclose(f));
}
int main(void){
 char dir[]="/tmp/diamond-save-XXXXXX";assert(mkdtemp(dir));
 char path[128],bak[128],tmp[128],btmp[128];
 snprintf(path,sizeof path,"%s/save",dir);snprintf(bak,sizeof bak,"%s/save.bak",dir);
 snprintf(tmp,sizeof tmp,"%s/save.tmp",dir);snprintf(btmp,sizeof btmp,"%s/save.bak.tmp",dir);
 Save s={.active=1,.hints=1,.effects=128,.music=64,.best={123,456}},t={0};
 assert(save_read(path,&t)==SAVE_NONE);
 assert(session_start(&s.session,1,42));s.session.game.score=99;session_tick(&s.session,1000);
 assert(save_write(path,&s));assert(save_read(path,&t)==SAVE_PRIMARY);assert(t.effects==128&&t.music==64);
 assert(t.active&&t.hints&&t.best[0]==123&&t.best[1]==456);
 assert(t.session.game.score==99&&t.session.bonus==s.session.bonus&&t.session.game.rng==s.session.game.rng&&!memcmp(t.session.game.cell,s.session.game.cell,64));
 unsigned char first[120],second[120],check[120];bytes(path,first,120);
 s.session.game.score=199;session_tick(&s.session,1000);assert(save_write(path,&s));
 bytes(path,second,120);bytes(bak,check,120);assert(!memcmp(first,check,120));
 assert(save_write(path,&s));bytes(bak,check,120);assert(!memcmp(first,check,120)); /* no rotation for duplicate */
 /* A completed temp is not committed until rename; ignore it on startup. */
 put(tmp,second,120);assert(save_read(path,&t)==SAVE_PRIMARY&&t.session.game.score==199);
 corrupt(path);assert(save_read(path,&t)==SAVE_BACKUP&&t.session.game.score==99);
 s.session.game.score=299;assert(save_write(path,&s));assert(save_read(path,&t)==SAVE_PRIMARY&&t.session.game.score==299);
 bytes(bak,check,120);assert(!memcmp(first,check,120)); /* never replace good backup with corrupt primary */
 /* Failure to create backup temp must leave the primary alone. */
 assert(!mkdir(btmp,0700));s.session.game.score=399;assert(!save_write(path,&s));assert(!rmdir(btmp));
 assert(save_read(path,&t)==SAVE_PRIMARY&&t.session.game.score==299);
 s.session.game.cell[0]=0;assert(!save_write(path,&s));
 s.active=0;assert(save_write(path,&s));assert(save_read(path,&t)==SAVE_PRIMARY&&!t.active&&t.best[1]==456);
 /* A valid inactive primary must not resurrect an older active game. */
 assert(!unlink(path));assert(save_read(path,&t)==SAVE_BACKUP&&t.active&&t.session.game.score==299);
 corrupt(bak);assert(save_read(path,&t)==SAVE_NONE&&t.session.game.score==299);
 /* Legacy DC01 format: exact fields through best scores and FNV checksum. */
 unsigned char legacy[116];memcpy(legacy,first,112);memcpy(legacy,"DC01",4);
 uint32_t hash=2166136261u;for(unsigned i=0;i<112;i++)hash=(hash^legacy[i])*16777619u;
 for(unsigned i=0;i<4;i++)legacy[112+i]=(unsigned char)(hash>>(8*i));
 put(path,legacy,116);assert(save_read(path,&t)==SAVE_PRIMARY&&t.effects==192&&t.music==64&&t.session.game.score==99);
 assert(save_write(path,&t));unsigned char old[116];bytes(bak,old,116);assert(!memcmp(old,legacy,116));
 assert(!unlink(path));assert(!unlink(bak));assert(!rmdir(dir));
 puts("Save tests: legacy migration, committed primary priority, corruption recovery, failed write and unchanged checkpoint");
 return 0;
}
