/* Native board preview using the player's original RO backgrounds. Gems use recreated faceted artwork. */
#include "ps.h"
#include "ro.h"
#include "mode.h"
#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void cues_load(Zip *z);
void cue(unsigned i);
void cue_volume(unsigned v);
void music_stop(void);
int music_start(unsigned volume);
int music_tick(unsigned volume);
static unsigned effects=192,music=64;
static int music_ready;
#define BX 100
#define BY 40
#define CELL 30
static uint32_t backdrop[VIEW_W*VIEW_H],menu_bg[VIEW_W*VIEW_H];
static int load_plane(uint32_t *dest,Zip *z,const char *name,unsigned id,int x,int y,int w,int h){
 unsigned n,pw,ph; uint32_t pal[256]; const uint8_t *px; Resource res;
 uint8_t *data=zip_read(z,name,&n);
 if(!data)return 0;
 int ok=ro_get(data,n,"aPLN",id,&res)&&ro_plane_bejeweled(res,&pw,&ph,pal,&px);
 if(ok)for(int j=0;j<h;j++)for(int i=0;i<w;i++)
 dest[(y+j)*VIEW_W+x+i]=pal[px[(unsigned)j*ph/h*pw+(unsigned)i*pw/w]];
 free(data);return ok;
}
/* Recreated faceted gem artwork, not original extracted sprites. */
static uint32_t shade(uint32_t c,int k){
 unsigned r=((c>>16)&255)*k/100,g=((c>>8)&255)*k/100,b=(c&255)*k/100;
 return ((r>255?255:r)<<16)|((g>255?255:g)<<8)|(b>255?255:b);
}
static void gem_paint(unsigned v,int x,int y){
 static const uint32_t colors[]={0,0xe13c34,0x49ca58,0x3086e8,0xf3d34a,0xb15ae1,0xef9239,0xe7eff8};
 static const signed char outlines[7][8][2]={
 {{-8,-12},{8,-12},{12,-8},{12,8},{8,12},{-8,12},{-12,8},{-12,-8}},
 {{0,-13},{8,-10},{12,0},{8,10},{0,13},{-8,10},{-12,0},{-8,-10}},
 {{-5,-12},{5,-12},{12,-5},{12,5},{5,12},{-5,12},{-12,5},{-12,-5}},
 {{0,-13},{7,-6},{13,0},{7,6},{0,13},{-7,6},{-13,0},{-7,-6}},
 {{0,-13},{6,-3},{12,8},{8,11},{0,11},{-8,11},{-12,8},{-6,-3}},
 {{-6,-12},{6,-12},{12,-4},{12,5},{6,12},{-6,12},{-12,5},{-12,-4}},
 {{-12,-8},{12,-8},{11,-4},{8,3},{0,12},{-8,3},{-11,-4},{-12,-6}}};
 if(v<1||v>7)return;
 const signed char (*p)[2]=outlines[v-1];uint32_t c=colors[v];
 for(int i=0;i<8;i++){int j=(i+1)%8;
  int ax=p[i][0],ay=p[i][1],bx=p[j][0],by=p[j][1];
  int u=ax*3/5,w=ay*3/5,z=bx*3/5,t=by*3/5;
  int k=ay+by<0?145:ay+by>8?55:85;
  tri(x+ax,y+ay,x+bx,y+by,x+u,y+w,shade(c,k),256);
  tri(x+u,y+w,x+bx,y+by,x+z,y+t,shade(c,k),256);
  tri(x,y-2,x+u,y+w,x+z,y+t,shade(c,ay+by<0?120:95),256);
  line(x+ax,y+ay,x+bx,y+by,shade(c,45),256);
 }
 line(x-5,y-6,x+1,y-8,0xffffff,256);
}
/* Cache the seven procedural gems once; sentinel is outside the RGB range. */
static uint32_t gem_cache[7][28*28];
static void gem_init(void){
 for(unsigned v=1;v<=7;v++){
  fill(0x01000000u);gem_paint(v,14,14);
  for(int y=0;y<28;y++)for(int x=0;x<28;x++)gem_cache[v-1][y*28+x]=fb[y*VIEW_W+x];
 }
}
static void gem_draw(unsigned v,int x,int y){
 if(v<1||v>7)return;
 for(int j=0;j<28;j++){
  int yy=y+j-14;if(yy<clip_y0||yy>=clip_y1)continue;
  for(int i=0;i<28;i++){
   int xx=x+i-14;if(xx<clip_x0||xx>=clip_x1)continue;
   uint32_t p=gem_cache[v-1][j*28+i];if(p!=0x01000000u)fb[yy*VIEW_W+xx]=p;
  }
 }
}
static int phase=-1, progress;
static unsigned swap_a,swap_b,chain;
static const uint8_t *clear_mask;
static const int8_t *fall_offset;
static void render(const Session *s,unsigned cursor,int armed,unsigned selected,int hints){
 const Game *g=&s->game;
 memcpy(fb,backdrop,sizeof backdrop);
 clip_x0=BX;clip_y0=BY;clip_x1=BX+240;clip_y1=BY+240;
 for(unsigned i=0;i<64;i++){
  int x=BX+(int)(i%8)*CELL+15,y=BY+(int)(i/8)*CELL+15;
  if(phase==ANIM_CLEAR&&clear_mask[i]&&progress>=2){
   int radius=progress*2;for(int d=0;d<4;d++){int dx=(d&1)?radius:-radius,dy=(d&2)?radius:-radius;rect(x+dx,y+dy,2,2,0xffdd99,256);}continue;
  }
  if(phase==ANIM_FALL)y-=fall_offset[i]*CELL*(6-progress)/6;
  if((phase==ANIM_SWAP||phase==ANIM_REJECT)&&(i==swap_a||i==swap_b)){
   unsigned j=i==swap_a?swap_b:swap_a;
   int p=phase==ANIM_REJECT?2*(progress>3?6-progress:progress):progress;
   x+=((int)(j%8)-(int)(i%8))*CELL*p/6;
   y+=((int)(j/8)-(int)(i/8))*CELL*p/6;
  }
  unsigned v=g->cell[i]; if(v<1||v>7)continue;
  gem_draw(v,x,y);
  if(armed&&i==selected)rect_frame(x-14,y-14,28,28,0xffdd44,256);
  if(phase<0&&i==cursor)rect_frame(x-15,y-15,30,30,armed?0xffdd44:0xffffff,256);
 }
 clip_reset();
 char label[40];snprintf(label,sizeof label,"%llu",(unsigned long long)g->score);
 ui_label("SCORE",52,115,1,0xffffff);ui_label(label,52,130,1,0xffffff);
 ui_label(armed?"SELECT NEIGHBOR":"CENTRE TO SELECT",220,290,1,0xffffff);
 snprintf(label,sizeof label,"LEVEL %u",s->level);ui_label(label,52,158,1,0xffffff);
 rect(40,180,44,8,0x222222,256);rect(40,180,(int)(44u*s->bonus/BONUS_MAX),8,0x55cc77,256);
 if(phase<0&&hints&&s->idle_ms>=HINT_MS&&!s->over&&!armed){unsigned a,b;if(game_hint(g,&a,&b)){
 int x=BX+(int)(a%8)*CELL+15,y=BY+(int)(a/8)*CELL+15;
 int u=BX+(int)(b%8)*CELL+15,v=BY+(int)(b/8)*CELL+15;
 rect_frame(x-14,y-14,28,28,0x66ffff,256);line(x,y,u,v,0x66ffff,256);
 }}
 if(phase==ANIM_CLEAR&&chain>1)ui_label("COMBO!",52,205,1,0xffdd88);
 if(s->over)ui_label("GAME OVER - CENTRE FOR MENU",187,20,1,0xffffff);
 present(fb);
}
static void animate(const Game *g,int kind,const uint8_t mask[64],const int8_t offset[64],unsigned a,unsigned b,void *ctx){
 if(kind==ANIM_SWAP){chain=0;cue(1);}else if(kind==ANIM_REJECT){chain=0;}else if(kind==ANIM_CLEAR){chain++;cue(chain==1?3:chain>6?9:chain+3);}else if(kind==ANIM_FALL)cue(4);
 Session preview=*(Session *)ctx;preview.game=*g;
 phase=kind;swap_a=a;swap_b=b;clear_mask=mask;fall_offset=offset;
 for(progress=0;progress<=6&&!quit_asked();progress++){
  render(&preview,64,0,64,0);sleep_us(18000);
 }
 phase=-1;clear_mask=0;fall_offset=0;
}
static void checkpoint(Save *state,const Session *s,int hints){
 state->hints=hints;state->effects=effects;state->music=music;
 if(s->level){state->session=*s;state->active=!s->over;
 if(s->game.score>state->best[s->action])state->best[s->action]=s->game.score;}
 if(!save_write("diamond-save.dat",state))logf_("Save failed");
}
static void menu_draw(int item,int hints,int pause,int active){
 memcpy(fb,menu_bg,sizeof menu_bg);darken(170);ui_label(pause?"PAUSED":"DIAMOND CRUSH",187,32,3,0xffffff);
 char volume[32],track[32];snprintf(volume,sizeof volume,"SFX %u%%",effects*100/256);
 if(music&&!music_ready)snprintf(track,sizeof track,"MUSIC: NO PCM");else snprintf(track,sizeof track,"MUSIC %u%%",music*100/256);
 const char *items[]={pause?"RESUME":active?"CONTINUE GAME":"NO SAVED GAME",pause?"MAIN MENU":"START CLASSIC GAME","START ACTION GAME",hints?"HINTS ON":"HINTS OFF","HELP","HIGH SCORES",volume,track,"EXIT"};
 for(int i=0;i<9;i++){if(i==item)rect(55,60+i*26,265,24,0x365d83,256);ui_label(items[i],187,65+i*26,2,0xffffff);}
 present(fb);
}
int game_main(void){
 Zip *z=zip_open("Bejeweled 1.0.ipg");
 if(!z){message("DIAMOND CRUSH","Place Bejeweled 1.0.ipg beside q2app.");while(!quit_asked())sleep_us(50000);return 1;}
 int ok=load_plane(backdrop,z,"bejeweled_game1.ro",1,0,0,VIEW_W,VIEW_H)&&load_plane(backdrop,z,"bejeweled_game2.ro",1,BX,BY,240,240);
 if(!load_plane(menu_bg,z,"bejeweled_game2.ro",2,0,0,VIEW_W,VIEW_H))memcpy(menu_bg,backdrop,sizeof menu_bg);
 if(ok&&snd_on())cues_load(z);
 gem_init();
 zip_close(z);
 if(!ok){message("RESOURCE ERROR","Could not decode original board.");while(!quit_asked())sleep_us(50000);return 1;}
 Save state={.hints=1,.effects=192,.music=64};save_read("diamond-save.dat",&state);
 effects=state.effects;music=state.music;cue_volume(effects);music_ready=music_start(music);
 Session s={0};unsigned cursor=0,selected=0;int armed=0,travel=0,dirty=1,menu=1,pause=0,item=0,hints=state.hints,help=0;
 uint64_t last=now_us(),last_draw=0;
 while(!quit_asked()){
  uint64_t now=now_us();if(music_ready){music_ready=music_tick(music);if(!music_ready)dirty=1;}unsigned ms=(unsigned)((now-last)/1000);last+= (uint64_t)ms*1000;
  if(!menu&&!help){int was=s.over;unsigned bonus=s.bonus,idle=s.idle_ms;session_tick(&s,ms);if(idle<HINT_MS&&s.idle_ms>=HINT_MS)dirty=1;if(!was&&s.over){cue(12);checkpoint(&state,&s,hints);dirty=1;}else if(s.action&&bonus>2000&&s.bonus<=2000)cue(11);if(s.action&&!s.over&&now-last_draw>=100000)dirty=1;}
  int k,a,b,c;
  while(next_event(&k,&a,&b,&c)){
   if(help){if((k=='k'&&a)||(k=='t'&&a=='u')){help=0;dirty=1;}continue;}
   if(k=='w'){if(a>200)a=200;if(a< -200)a=-200;travel+=a;
    while(travel>=5){if(menu)item=(item+1)%9;else cursor=(cursor+1)%64;travel-=5;}
    while(travel<=-5){if(menu)item=(item+8)%9;else cursor=(cursor+63)%64;travel+=5;}dirty=1;}
   int choose=k=='k'&&a&&b==K_CENTRE;
   if(menu&&k=='t'&&a=='u'&&c>=60&&c<294&&b>=55&&b<320){item=(c-60)/26;choose=1;}
   if(menu){
    if(k=='k'&&a&&b==K_RETURN){if(pause){menu=0;pause=0;dirty=1;}else {checkpoint(&state,&s,hints);return 0;}}
    if(k=='k'&&a&&b==K_PREV)item=(item+8)%9;
    if(k=='k'&&a&&b==K_NEXT)item=(item+1)%9;
    if(choose){
     if(item==6){effects=effects==0?64:effects==64?128:effects==128?192:effects==192?256:0;cue_volume(effects);cue(0);checkpoint(&state,&s,hints);}
     if(item==7){music=music==0?64:music==64?128:music==128?192:music==192?256:0;music_ready=music_start(music);checkpoint(&state,&s,hints);}
     if(item==8){checkpoint(&state,&s,hints);return 0;}
     if(item==3){hints=!hints;checkpoint(&state,&s,hints);}
     if(item==4){help=1;message("HOW TO PLAY","Wheel selects a gem. Centre selects it, then choose a neighboring gem and press centre to swap. Match three or more. Return pauses.");}
     if(item==5){char label[128];snprintf(label,sizeof label,"Classic: %llu\nAction: %llu",(unsigned long long)state.best[0],(unsigned long long)state.best[1]);help=1;message("HIGH SCORES",label);}
     if(item==0){if(pause||state.active){if(!pause)s=state.session;menu=0;pause=0;armed=0;}}
     if(item==1&&pause){checkpoint(&state,&s,hints);pause=0;item=0;}
     else if(item==1||item==2){if(!session_start(&s,item==2,(uint32_t)now))return 1;cursor=0;armed=0;cue(14);menu=0;pause=0;checkpoint(&state,&s,hints);}
    }
    dirty=1;continue;
   }
   if(s.over){if(choose||(k=='k'&&a&&b==K_RETURN)){menu=1;pause=0;item=0;dirty=1;}continue;}
   if(k=='t'&&a=='u'&&b>=BX&&b<BX+240&&c>=BY&&c<BY+240){cursor=(unsigned)((c-BY)/CELL*8+(b-BX)/CELL);choose=1;}
   if(k=='k'&&a){
    if(b==K_RETURN){if(armed)armed=0;else{menu=1;pause=1;item=0;checkpoint(&state,&s,hints);}}
    if(b==K_PREV)cursor=(cursor+63)%64;
    if(b==K_NEXT)cursor=(cursor+1)%64;
    dirty=1;
   }
   if(choose){if(armed){unsigned level=s.level;int moved=session_swap_frames(&s,selected,cursor,0,animate,&s);if(moved==1)checkpoint(&state,&s,hints);else if(moved==0)cue(2);if(s.level>level){cue(10);render(&s,cursor,0,selected,0);ui_label("LEVEL UP!",187,20,2,0xffdd88);present(fb);for(int wait=0;wait<12&&!quit_asked();wait++)sleep_us(25000);}if(s.over)cue(s.action?12:13);last=now_us();armed=0;}else{selected=cursor;armed=1;cue(0);}dirty=1;}
  }
  if(dirty&&!help){if(menu)menu_draw(item,hints,pause,state.active);else render(&s,cursor,armed,selected,hints);dirty=0;last_draw=now_us();}
  sleep_us(menu||help||s.over?30000:15000);
 }
 checkpoint(&state,&s,hints);
 return 0;
}
