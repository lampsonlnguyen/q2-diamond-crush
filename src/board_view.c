/* Native board preview using the player's original RO backgrounds. Gems are temporary drawings. */
#include "ps.h"
#include "ro.h"
#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#define BX 100
#define BY 40
#define CELL 30
static uint32_t backdrop[VIEW_W*VIEW_H];
static int load_plane(Zip *z,const char *name,unsigned id,int x,int y,int w,int h){
 unsigned n,pw,ph; uint32_t pal[256]; const uint8_t *px; Resource res;
 uint8_t *data=zip_read(z,name,&n);
 if(!data)return 0;
 int ok=ro_get(data,n,"aPLN",id,&res)&&ro_plane_bejeweled(res,&pw,&ph,pal,&px);
 if(ok)for(int j=0;j<h;j++)for(int i=0;i<w;i++)
 backdrop[(y+j)*VIEW_W+x+i]=pal[px[(unsigned)j*ph/h*pw+(unsigned)i*pw/w]];
 free(data);return ok;
}
static void render(const Game *g,unsigned cursor,int armed){
 static const uint32_t colors[]={0,0xe13c34,0x49ca58,0x3086e8,0xf3d34a,0xb15ae1,0xef9239,0xe7eff8};
 for(unsigned i=0;i<VIEW_W*VIEW_H;i++)fb[i]=backdrop[i];
 for(unsigned i=0;i<64;i++){
  int x=BX+(int)(i%8)*CELL+15,y=BY+(int)(i/8)*CELL+15;
  unsigned v=g->cell[i]; if(v<1||v>7)continue;
  uint32_t c=colors[v];
  if(v%3==0)disc(x,y,11,c,256);
  else if(v%3==1){tri(x,y-12,x-12,y,x+12,y,c,256);tri(x,y+12,x-12,y,x+12,y,c,256);}
  else rect(x-10,y-10,21,21,c,256);
  line(x-5,y-5,x+2,y-7,0xffffff,180);
  if(i==cursor)rect_frame(x-15,y-15,30,30,armed?0xffdd44:0xffffff,256);
 }
 char s[40];snprintf(s,sizeof s,"%llu",(unsigned long long)g->score);
 ui_label("SCORE",52,115,1,0xffffff);ui_label(s,52,130,1,0xffffff);
 ui_label(armed?"SELECT NEIGHBOR":"CENTRE TO SELECT",220,290,1,0xffffff);
 if(!game_hint(g,0,0))ui_label("NO MOVES - PLAY TO RESTART",187,20,1,0xffffff);
 present(fb);
}
int game_main(void){
 Zip *z=zip_open("Bejeweled 1.0.ipg");
 if(!z){message("BEJEWELED","Place Bejeweled 1.0.ipg beside q2app.");while(!quit_asked())sleep_us(50000);return 1;}
 int ok=load_plane(z,"bejeweled_game1.ro",1,0,0,VIEW_W,VIEW_H)&&load_plane(z,"bejeweled_game2.ro",1,BX,BY,240,240);
 zip_close(z);
 if(!ok){message("RESOURCE ERROR","Could not decode original board.");while(!quit_asked())sleep_us(50000);return 1;}
 Game g;if(!game_init(&g,(uint32_t)now_us()))return 1;
 unsigned cursor=0,selected=0;int armed=0,travel=0,dirty=1;
 while(!quit_asked()){
  int k,a,b,c;
  while(next_event(&k,&a,&b,&c)){
   if(k=='w'){if(a>200)a=200;if(a< -200)a=-200;travel+=a;while(travel>=5){cursor=(cursor+1)%64;travel-=5;}while(travel<=-5){cursor=(cursor+63)%64;travel+=5;}dirty=1;}
   if(k=='t'&&a=='u'&&b>=BX&&b<BX+240&&c>=BY&&c<BY+240){
    cursor=(unsigned)((c-BY)/CELL*8+(b-BX)/CELL);
    if(armed){game_swap(&g,selected,cursor,0);armed=0;}else{selected=cursor;armed=1;}dirty=1;
   }
   if(k=='k'&&a){
    if(b==K_RETURN){if(armed)armed=0;else return 0;}
    if(b==K_CENTRE){if(armed){game_swap(&g,selected,cursor,0);armed=0;}else{selected=cursor;armed=1;}}
    if(b==K_PREV)cursor=(cursor+63)%64;
    if(b==K_NEXT)cursor=(cursor+1)%64;
    if(b==K_PLAY&&!game_hint(&g,0,0)){if(!game_init(&g,(uint32_t)now_us()))return 1;armed=0;}
    dirty=1;
   }
  }
  if(dirty){render(&g,cursor,armed);dirty=0;}sleep_us(15000);
 }
 return 0;
}
