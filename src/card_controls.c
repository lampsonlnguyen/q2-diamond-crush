#include "card_controls.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
static int number(const char **p,unsigned *n){
 const char *s=*p;unsigned v=0,digits=0;
 while(*s>='0'&&*s<='9'){if(++digits>3)return 0;v=v*10+(unsigned)(*s++-'0');}
 if(!digits||v>100)return 0;
 *p=s;*n=v;return 1;
}
int card_volume_parse(const char *message,unsigned *level,char arg[5]){
 if(!message||!level||!arg||strncmp(message,"v ",2))return 0;
 const char *p=message+2;unsigned v,a;
 if(!number(&p,&v))return 0;
 char tmp[5]="";
 if(*p==' '){
  p++;int hard=*p=='h';if(hard)p++;
  if(!number(&p,&a)||*p)return 0;
  snprintf(tmp,sizeof tmp,"%s%u",hard?"h":"",a);
 }else if(*p)return 0;
 *level=v;memcpy(arg,tmp,sizeof tmp);return 1;
}
int card_volume_write(const char *path,int level){
 if(level < -1||level>100)return 0;
 char tmp[128];int n=snprintf(tmp,sizeof tmp,"%s.tmp",path);
 if(n<0||(unsigned)n>=sizeof tmp)return 0;
 FILE *f=fopen(tmp,"wb");if(!f)return 0;
 int ok=level<0?fputs("?\n",f)>=0:fprintf(f,"%d\n",level)>0;
 if(fclose(f))ok=0;
 if(ok&&!rename(tmp,path))return 1;
 unlink(tmp);return 0;
}
int card_dim_write(const char *path,int dim){
 if(!dim){unlink(path);return access(path,0)!=0;}
 FILE *f=fopen(path,"wb");if(!f)return 0;
 return fclose(f)==0;
}
