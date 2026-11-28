#define _POSIX_C_SOURCE 200809L
#include "save.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
int main(void){
 char path[]="/tmp/diamond-save-XXXXXX";int fd=mkstemp(path);assert(fd>=0);close(fd);
 Save s={.active=1,.hints=1,.effects=128,.music=64,.best={123,456}},t={0};
 assert(session_start(&s.session,1,42));s.session.game.score=99;session_tick(&s.session,1000);
 assert(save_write(path,&s));assert(save_read(path,&t));assert(t.effects==128&&t.music==64);assert(t.active&&t.hints&&t.best[0]==123&&t.best[1]==456);
 assert(t.session.game.score==99&&t.session.bonus==s.session.bonus&&t.session.game.rng==s.session.game.rng&&!memcmp(t.session.game.cell,s.session.game.cell,64));
 FILE *f=fopen(path,"r+b");assert(f);assert(fputc('X',f)!=EOF);fclose(f);assert(!save_read(path,&t));assert(t.best[1]==456);
 s.session.game.cell[0]=0;assert(!save_write(path,&s));s.active=0;assert(save_write(path,&s));assert(save_read(path,&t)&&!t.active&&t.best[1]==456);unlink(path);return 0;
}
