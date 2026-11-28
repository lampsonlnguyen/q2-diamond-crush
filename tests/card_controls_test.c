#include "card_controls.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
int main(void){
 unsigned v=999;char arg[5];
 assert(card_volume_parse("v 42",&v,arg)&&v==42&&!arg[0]);
 assert(card_volume_parse("v 1 100",&v,arg)&&v==1&&!strcmp(arg,"100"));
 assert(card_volume_parse("v 100 h100",&v,arg)&&v==100&&!strcmp(arg,"h100"));
 assert(!card_volume_parse("v 101",&v,arg));assert(!card_volume_parse("v -1",&v,arg));
 assert(!card_volume_parse("v 30 h101",&v,arg));assert(!card_volume_parse("v 30 2 extra",&v,arg));
 assert(!card_volume_parse("v 30 ",&v,arg));assert(!card_volume_parse("k d 218",&v,arg));
 const char *p="/tmp/dc-controls-test";char buf[8];
 assert(card_volume_write(p,-1));FILE *f=fopen(p,"rb");assert(f&&fgets(buf,sizeof buf,f)&&!strcmp(buf,"?\n"));fclose(f);
 assert(card_volume_write(p,75));f=fopen(p,"rb");assert(f&&fgets(buf,sizeof buf,f)&&!strcmp(buf,"75\n"));fclose(f);
 assert(!card_volume_write(p,101));unlink(p);
 assert(card_dim_write(p,1)&&!access(p,0));assert(card_dim_write(p,0)&&access(p,0));return 0;
}
