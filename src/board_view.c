/* Native compatibility renderer using player-supplied original RO backgrounds and local gem textures. */
#include "ps.h"
#include "ro.h"
#include "mode.h"
#include "save.h"
#include "title.h"
#include "menu.h"
#include "original.h"
#include "board_input.h"
#include "board_layout.h"
#include "anim_clock.h"
#include "tutorial.h"
#include "gem_atlas.h"
#include "../build/builtin_gems.h"
#include "gem_render.h"
#include "hud.h"
#include "idle_redraw.h"
#include "cues.h"
#include "memory_stats.h"
static Tutorial lesson;
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
void music_stop(void);
int music_start(unsigned volume);
int music_volume(unsigned volume);
int music_tick(unsigned volume);
static unsigned effects=192,music=64;
static int music_ready,audio_system,audio_state=AUDIO_SYSTEM;
#define AUDIO_PREF "audio-source.cfg"
#define BX BOARD_X
#define BY BOARD_Y
#define CELL BOARD_CELL
static uint32_t backdrop[VIEW_W*VIEW_H];
static unsigned scene=1;
static unsigned visual_tick;
static uint64_t gain_points, gain_until;
static unsigned meter_shown;
static uint64_t meter_clock;
static void meter_reset(void){meter_clock=0;}
static void meter_update(const Session *s,uint64_t now){
 if(!meter_clock)meter_shown=s->bonus;
 else {uint64_t ms=(now-meter_clock)/1000;if(!ms&&!s->over)return;meter_shown=hud_meter_step(meter_shown,s->bonus,ms>1000?1000:(unsigned)ms);}
 meter_clock=now;
 if(s->over)meter_shown=s->bonus;
}

/* Validate both source planes before updating the visible scene. */
static int load_scene_with_secondary(Zip *z,unsigned id,const uint8_t *b,unsigned bn){
 unsigned an=0,aw,ah,bw,bh;Resource ar,br;uint32_t ap[256],bp[256];const uint8_t *ax,*bx;
 uint8_t *a=zip_read(z,"bejeweled_game1.ro",&an);
 int ok=ro_get(a,an,"aPLN",id,&ar)&&ro_plane_bejeweled(ar,&aw,&ah,ap,&ax)&&aw==320&&ah==240
 &&ro_get(b,bn,"aPLN",1,&br)&&ro_plane_bejeweled(br,&bw,&bh,bp,&bx)&&bw==240&&bh==240;
 if(ok)board_scene_render(backdrop,ax,ap,bx,bp);
 free(a);return ok;
}
static int load_scene(Zip *z,unsigned id){
 unsigned n=0;uint8_t *b=zip_read(z,"bejeweled_game2.ro",&n);
 int ok=load_scene_with_secondary(z,id,b,n);free(b);return ok;
}
static void scene_load(unsigned level){
 unsigned id=1+(level-1)%6;if(id==scene)return;
 Zip *z=zip_open("Bejeweled 1.0.ipg");if(!z)return;
 if(load_scene(z,id))scene=id;
 else logf_("Scene %u could not be loaded; retaining scene %u",id,scene);
 zip_close(z);
}
/* Do not silently substitute independently drawn gems. The existing
 * atlas format can also carry higher quality authorized original captures. */
static uint32_t gem_cache[GEM_COUNT][GEM_PIXELS];
static GemRender gem_render;
static int gem_init(void){
 if(gem_atlas_load("gems.dct",gem_cache)){gem_render_init(&gem_render,gem_cache);logf_("Loaded player-supplied gem textures");return 1;}
 if(gem_atlas_load("gems-cc0.dct",gem_cache)){gem_render_init(&gem_render,gem_cache);logf_("Loaded Bondoki CC0 alternative gem textures (not original)");return 1;}
 memcpy(gem_cache,builtin_gems,sizeof gem_cache);
 gem_render_init(&gem_render,gem_cache);
 logf_("Loaded embedded Bondoki CC0 fallback gem textures (not original)");
 return 1;
}
static void gem_draw(unsigned v,int x,int y){
 gem_render_draw(&gem_render,fb,v,x,y,clip_x0,clip_y0,clip_x1,clip_y1);
}
static void gem_fade(unsigned v,int x,int y,int size,unsigned opacity){
 if(v<1||v>GEM_COUNT)return;
 gem_render_fade(gem_cache[v-1],fb,x,y,size,opacity,clip_x0,clip_y0,clip_x1,clip_y1);
}
static void sparkle(int x,int y,int radius,uint32_t color,int alpha){
 line(x-radius,y,x+radius,y,color,alpha);
 line(x,y-radius,x,y+radius,color,alpha);
 if(radius>3){line(x-2,y-2,x+2,y+2,color,alpha/2);line(x+2,y-2,x-2,y+2,color,alpha/2);}
}
static int phase=-1, progress;
enum { FRAMES=10 };
static unsigned swap_a,swap_b,chain;
static unsigned cascade_points,cascade_cell,cascade_size;
static uint64_t animation_base_points;
static const uint8_t *clear_mask;
static const int8_t *fall_offset;
static void corners(int x,int y,uint32_t color,int alpha){
 for(int dy=-1;dy<=1;dy+=2)for(int dx=-1;dx<=1;dx+=2){
  int u=x+dx*(CELL/2-1),v=y+dy*(CELL/2-1);
  line(u,v,u-dx*6,v,color,alpha);line(u,v,u,v-dy*6,color,alpha);
 }
}
static void compose(const Session *s,unsigned cursor,int armed,unsigned selected,int hints){
 const Game *g=&s->game;
 memcpy(fb,backdrop,sizeof backdrop);
 clip_x0=BX;clip_y0=BY;clip_x1=BX+BOARD_SIDE;clip_y1=BY+BOARD_SIDE;
 for(unsigned i=0;i<64;i++){
  int x=BX+(int)(i%8)*CELL+CELL/2,y=BY+(int)(i/8)*CELL+CELL/2;
  if(phase==ANIM_CLEAR&&clear_mask[i]){
   if(progress<7){
    gem_fade(g->cell[i],x,y,BOARD_GEM_SIZE-progress*4,(unsigned)(255-progress*34));
    if(progress<3)sparkle(x,y,8+progress*2,0xffffff,220-progress*35);
   }
   int radius=3+progress*2,alpha=256-progress*22;
   for(int d=0;d<8;d++){
    static const int dx[]={-3,-2,0,2,3,2,0,-2},dy[]={0,-2,-3,-2,0,2,3,2};
    int px=x+dx[d]*radius/3,py=y+dy[d]*radius/3;
    static const uint32_t colors[]={0xffffff,0xff7777,0x9aff98,0x85cfff,0xffef87,0xf2a0ff,0xffc077,0xffffff};
    sparkle(px,py,progress<5?3:1,colors[g->cell[i]<=7?g->cell[i]:0],alpha);
   }
   if(progress<5)sparkle(x,y,8-progress,0xffffff,alpha);
   continue;
  }
  if(phase==ANIM_FALL){int remain=FRAMES-progress;y-=fall_offset[i]*CELL*(FRAMES*FRAMES-progress*progress)/(FRAMES*FRAMES);if(remain<=2&&fall_offset[i])y+=remain==1?2:0;}
  if((phase==ANIM_SWAP||phase==ANIM_REJECT)&&(i==swap_a||i==swap_b)){
   unsigned j=i==swap_a?swap_b:swap_a;
   int p=phase==ANIM_REJECT?2*(progress>FRAMES/2?FRAMES-progress:progress):progress;
   int eased=p*p*(3*FRAMES-2*p);
   x+=((int)(j%8)-(int)(i%8))*CELL*eased/(FRAMES*FRAMES*FRAMES);
   y+=((int)(j/8)-(int)(i/8))*CELL*eased/(FRAMES*FRAMES*FRAMES);
  }
  unsigned v=g->cell[i]; if(v<1||v>7)continue;
  gem_draw(v,x,y);
  if(phase<0&&!s->over&&i==(visual_tick/3)%64&&visual_tick%3!=2)sparkle(x-5,y-7,visual_tick%3?4:2,0xffffff,220);
  if(armed&&i==selected)corners(x,y,0xffdd44,256);
  if(phase<0&&i==cursor)corners(x,y,armed?0xffdd44:0xffffff,256);
 }
 clip_reset();
 char label[40];snprintf(label,sizeof label,"%llu",(unsigned long long)g->score);
 meter_update(s,now_us());
 hud_frame(fb,meter_shown,s->action&&s->bonus<2000);
 if(original_ready()){original_number(fb,HUD_CENTER,48,g->score,150);original_number(fb,HUD_CENTER,81,s->level,112);}
 else {menu_text(fb,label,HUD_CENTER,50,0xffffff);snprintf(label,sizeof label,"%u",s->level);menu_text(fb,label,HUD_CENTER,82,0xffffff);}
 if(phase<0&&!s->over&&((lesson.stage==TUTORIAL_GUIDED)||(hints&&s->idle_ms>=HINT_MS&&!armed&&lesson.stage==TUTORIAL_OFF))){unsigned a,b;if(game_hint(g,&a,&b)){
 int x=BX+(int)(a%8)*CELL+CELL/2,y=BY+(int)(a/8)*CELL+CELL/2;
 int u=BX+(int)(b%8)*CELL+CELL/2,v=BY+(int)(b/8)*CELL+CELL/2;
 int pulse=100+(int)(visual_tick%6)*25;
 corners(x,y,0x66ffff,pulse);corners(u,v,0x66ffff,pulse);
 int px=x+(u-x)*(int)(visual_tick%5)/4,py=y+(v-y)*(int)(visual_tick%5)/4;
 /* Original manual describes a directional arrow hint. */
 int dx=(u-x)/CELL,dy=(v-y)/CELL;
 line(x+dx*6,y+dy*6,u-dx*5,v-dy*5,0x0a203c,240);
 line(x+dx*6,y+dy*6,u-dx*5,v-dy*5,0xffffff,pulse);
 line(u-dx*5,v-dy*5,u-dx*11-dy*5,v-dy*11+dx*5,0xffffff,pulse);
 line(u-dx*5,v-dy*5,u-dx*11+dy*5,v-dy*11-dx*5,0xffffff,pulse);
 sparkle(px,py,3,0xffffff,pulse);
 }}
 if(phase==ANIM_CLEAR){
  int x=BX+(int)(cascade_cell%8)*CELL+CELL/2;
  int y=BY+(int)(cascade_cell/8)*CELL+3-progress;
  if(original_ready())original_number(fb,x,y,cascade_points,145);
  else {snprintf(label,sizeof label,"+%u",cascade_points);menu_text(fb,label,x,y,0xffdd88);}
  if(chain>1||cascade_size>=4){if(original_ready())original_message(fb,220,10,167,160);else menu_text(fb,"Excellent!",220,10,0xffdd88);}
 }
 uint64_t overlay_now=now_us();
 if(phase<0&&gain_until>overlay_now){int y=25-(int)((gain_until-overlay_now)/100000);if(original_ready())original_number(fb,220,y,gain_points,135);else {snprintf(label,sizeof label,"+%llu",(unsigned long long)gain_points);menu_text(fb,label,220,y,0xffdd88);}}
 if(s->over&&lesson.stage==TUTORIAL_OFF){
  rect(100,86,240,146,0x09152b,235);rect_frame(100,86,240,146,0xa6c7ff,220);
  if(original_ready()){original_message(fb,220,94,s->action?163:162,190);original_message(fb,220,126,164,190);}
  else menu_text(fb,"Game Over",220,112,0xffffff);
  menu_text(fb,"Final score",220,160,0xffffff);
  if(original_ready())original_number(fb,220,178,g->score,160);
  else {snprintf(label,sizeof label,"%llu",(unsigned long long)g->score);menu_text(fb,label,220,178,0xffffff);}
  menu_text(fb,"Centre: main menu",220,207,0xdce6ff);
 }
 if(lesson.stage!=TUTORIAL_OFF&&phase<0){
  rect(0,300,375,20,0x09152b,230);
  const char *tip=lesson.stage==TUTORIAL_GUIDED?(armed?"Swap with the highlighted neighbor":"Select a highlighted gem"):lesson.stage==TUTORIAL_PRACTICE?"Now find another match of three":"Well done! Centre to return";
  menu_text(fb,tip,187,301,0xffffff);
  if(lesson.stage==TUTORIAL_DONE){
   rect(100,105,240,105,0x09152b,235);
   if(original_ready())original_message(fb,220,118,167,220);
   else menu_text(fb,"Excellent!",220,121,0xffffff);
   menu_text(fb,"Practice complete",220,161,0xffffff);
  }
 }
}
static void render(const Session *s,unsigned cursor,int armed,unsigned selected,int hints){
 compose(s,cursor,armed,selected,hints);present(fb);
}
static void render_meter(const Session *s){
 for(int y=HUD_METER_Y0;y<HUD_METER_Y1;y++){
  unsigned at=(unsigned)y*VIEW_W+HUD_METER_X0;
  memcpy(fb+at,backdrop+at,(HUD_METER_X1-HUD_METER_X0)*sizeof *fb);
 }
 hud_meter_draw(fb,meter_shown,s->action&&s->bonus<2000);
 present_region(fb,HUD_METER_X0,HUD_METER_Y0,HUD_METER_X1,HUD_METER_Y1);
}
static void animate(const Game *g,int kind,const uint8_t mask[64],const int8_t offset[64],unsigned a,unsigned b,void *ctx){
 if(kind==ANIM_SWAP||kind==ANIM_REJECT){chain=0;animation_base_points=0;cue(CUE_SWAP);}else if(kind==ANIM_CLEAR)chain++;
 Session preview=*(Session *)ctx;preview.game=*g;
 /* Clear displays the score before the current award; fall displays it
  * afterward. Use the same score rules as the committed session. */
 preview.game.score=session_score_after(((Session *)ctx)->game.score,animation_base_points,preview.level);
 if(kind==ANIM_CLEAR){
  uint8_t marks[64];unsigned base;cascade_size=game_matches(g,marks,&base);
  cue(cue_match(chain,cascade_size));
  uint64_t points=game_cascade_points(base,chain);
  cascade_points=(unsigned)session_score_after(0,points,preview.level);
  animation_base_points+=points;
  cascade_cell=0;for(unsigned i=0;i<64;i++)if(mask[i]){cascade_cell=i;break;}
 }
 phase=kind;swap_a=a;swap_b=b;clear_mask=mask;fall_offset=offset;
 unsigned frame_us=16000;
 if(kind==ANIM_FALL){unsigned deepest=0;for(unsigned i=0;i<64;i++)if((unsigned)offset[i]>deepest)deepest=(unsigned)offset[i];frame_us=10000+deepest*1800;}
 /* Preserve the existing nominal duration on a slow framebuffer.
  * Intermediate frames may be skipped; both endpoints still render. */
 uint64_t started=now_us();
 int landed=0;progress=0;
 while(!quit_asked()){
  if(kind==ANIM_FALL&&progress>=FRAMES-1&&!landed){cue(CUE_LAND);landed=1;}
  render(&preview,64,0,64,0);
  unsigned wait=anim_wait_until(now_us()-started,frame_us,(unsigned)progress+1);
  if(wait&&!quit_asked())sleep_us(wait);
  if(progress==FRAMES)break;
  unsigned next=anim_frame_at(now_us()-started,frame_us,FRAMES);
  /* Sleep may wake early; avoid duplicating a frame or busy-spinning. */
  while(next<=(unsigned)progress&&!quit_asked()){
   wait=anim_wait_until(now_us()-started,frame_us,(unsigned)progress+1);
   if(wait)sleep_us(wait);
   next=anim_frame_at(now_us()-started,frame_us,FRAMES);
  }
  progress=(int)next;
 }
 phase=-1;clear_mask=0;fall_offset=0;
}
static void start_effect(const Session *s,unsigned cursor){
 if(quit_asked())return;
 cue(CUE_GO);
 for(unsigned i=0;i<12&&!quit_asked();i++){
  compose(s,cursor,0,64,0);
  if(original_ready())original_message(fb,220,128,166,256);
  else menu_text(fb,"Go!",220,128,0xffffff);
  present(fb);sleep_us(25000);
 }
}
enum { ACTION_CHECKPOINT_US=10000000 };
static uint64_t last_checkpoint;
static void checkpoint(Save *state,const Session *s,int hints){
 if(lesson.stage!=TUTORIAL_OFF)return;
 state->hints=hints;state->effects=effects;state->music=music;
 if(s->level){state->session=*s;state->active=!s->over;
 if(s->game.score>state->best[s->action])state->best[s->action]=s->game.score;}
 int saved=save_write("diamond-save.dat",state);
 if(saved==SAVE_WRITE_FAILED)logf_("Save failed; keeping last committed checkpoint");
 else if(saved==SAVE_WRITE_UNSYNCED)logf_("Save published; SD directory sync unavailable");
 last_checkpoint=now_us();
}
static int title_ready;
static int asset_notice(ResourceNotice notice,const char *detail){
 title_unload();title_ready=0;
 logf_("Resource error: %s",detail);
 menu_resource_notice(fb,notice);present(fb);present(fb);
 while(!quit_asked()){
  int k,a,b,c;
  for(unsigned i=0;i<64&&!quit_asked()&&next_event(&k,&a,&b,&c);i++)
   if(k=='k'&&a&&(b==K_RETURN||b==K_CENTRE))return 1;
  sleep_us(50000);
 }
 return 1;
}
static uint64_t title_started,title_last_frame;
enum { TITLE_FRAME_US=60000, TITLE_MIN_US=750000 };
static void splash_frame(void){
 if(!title_ready||quit_asked())return;
 uint64_t now=now_us();
 if(title_last_frame&&now-title_last_frame<TITLE_FRAME_US)return;
 title_frame(fb,(unsigned)((now-title_started)/30000u));present(fb);title_last_frame=now;
}
static void splash_begin(void){
 title_ready=title_load("title.dct");
 title_started=now_us();title_last_frame=0;
 if(title_ready){logf_("Approved title.dct loaded");splash_frame();present(fb);}
 else {logf_("Approved title.dct missing or invalid; install beside q2app");
  message("DIAMOND CRUSH","Loading original game resources. Install title.dct beside q2app for the approved title artwork.");
 }
}
static void splash_finish(void){
 /* Launch-key releases and residual wheel/touch events must not dismiss
  * the title or accidentally select a menu item. SIGTERM still exits. */
 while(!quit_asked()&&now_us()-title_started<TITLE_MIN_US){
  int k,a,b,c;for(unsigned i=0;i<64&&next_event(&k,&a,&b,&c);i++){}
  splash_frame();sleep_us(15000);
 }
 int k,a,b,c;for(unsigned i=0;i<256&&next_event(&k,&a,&b,&c);i++){}
 logf_("Startup resources ready after %llu ms; releasing title graphics",(unsigned long long)((now_us()-title_started)/1000));
 title_unload();title_ready=0;
}
enum { MENU_MAIN=0, MENU_PAUSE, MENU_VOLUME, MENU_OPTIONS };
enum { ACT_CONTINUE, ACT_CLASSIC, ACT_ACTION, ACT_VOLUME, ACT_OPTIONS, ACT_HELP, ACT_SCORES, ACT_EXIT, ACT_MAIN, ACT_EFFECTS, ACT_MUSIC, ACT_HINTS, ACT_BRIGHTNESS, ACT_MASTER_UP, ACT_MASTER_DOWN, ACT_AUDIO_SOURCE, ACT_BACK };
typedef struct { const char *label; int action; } MenuEntry;
static unsigned menu_entries(MenuEntry *e,int page,int active,int hints){
 unsigned n=0;
 #define ADD(label_,action_) do { e[n++]=(MenuEntry){label_,action_}; } while(0)
 static char vol[40],track[40],master[40],bright[40];
 snprintf(vol,sizeof vol,"Set Effects Volume: %u%%",effects*100/256);
 snprintf(track,sizeof track,"Game Music: %s",music?"On":"Off");
 int sysvol=platform_volume();
 if(sysvol>=0)snprintf(master,sizeof master,"Raise Volume: %d%%",sysvol);
 else snprintf(master,sizeof master,"Volume: System");
 snprintf(bright,sizeof bright,"Brightness: %s",platform_dim()?"Minimum":"System");
 if(page==MENU_MAIN){
  if(active)ADD("Continue Game",ACT_CONTINUE);
  ADD("Start Classic Game",ACT_CLASSIC);ADD("Start Action Game",ACT_ACTION);
  ADD("Volume",ACT_VOLUME);ADD("Options",ACT_OPTIONS);ADD("Help",ACT_HELP);
  ADD("High Scores",ACT_SCORES);ADD("Exit",ACT_EXIT);
 }else if(page==MENU_PAUSE){
  ADD("Resume Game",ACT_CONTINUE);ADD("Volume",ACT_VOLUME);ADD("Options",ACT_OPTIONS);
  ADD("Main Menu",ACT_MAIN);ADD("Exit",ACT_EXIT);
 }else if(page==MENU_VOLUME){
  ADD(master,ACT_MASTER_UP);ADD("Lower Volume",ACT_MASTER_DOWN);ADD(vol,ACT_EFFECTS);ADD("Back",ACT_BACK);
 }else{
  ADD(audio_system?"Audio Source: System":"Audio Source: Game",ACT_AUDIO_SOURCE);ADD(track,ACT_MUSIC);ADD(vol,ACT_EFFECTS);ADD(bright,ACT_BRIGHTNESS);ADD(hints?"Show Hints: On":"Show Hints: Off",ACT_HINTS);ADD("Back",ACT_BACK);
 }
 #undef ADD
 return n;
}
static void menu_draw(int item,int hints,int page,int active){
 /* Custom landscape and logo are restricted to the title screen. The
  * neutral menu fallback is temporary until original menu art is verified. */
 fill(0x131b48);menu_text(fb,"Diamond Crush",MENU_CENTER,16,0xffffff);
 const char *heading=page==MENU_PAUSE?"PAUSED":page==MENU_VOLUME?"VOLUME":page==MENU_OPTIONS?"OPTIONS":"";
 if(*heading)menu_text(fb,heading,MENU_CENTER,39,0xffffff);
 MenuEntry entries[MENU_MAX_ROWS];unsigned count=menu_entries(entries,page,active,hints);
 for(unsigned i=0;i<count;i++)menu_button(fb,entries[i].label,count,i,(int)i==item,1);
 if(page==MENU_OPTIONS||page==MENU_VOLUME){
  const char *notice=audio_state==AUDIO_SWITCHING?"Switching audio...":audio_state==AUDIO_ERROR?"Audio unavailable; switch source":audio_system?"System music; game sounds muted":music&&!music_ready?"Music files not installed":"";
  if(*notice)menu_text(fb,notice,MENU_CENTER,294,0xdce6ff);
 }
 present(fb);
}
int game_main(void){
 splash_begin();
 Save state={.hints=1,.effects=192,.music=64};
 int saved=save_read("diamond-save.dat",&state);
 if(saved==SAVE_BACKUP)logf_("Recovered last valid backup checkpoint");
 audio_system=audio_pref_read(AUDIO_PREF);
 if(!platform_audio_select(audio_system)){audio_system=0;platform_audio_select(0);logf_("Legacy launch: system music handoff unavailable");}
 int cues_loaded=0;
 uint64_t phase_start=now_us();
 /* Distinguish a missing archive from one present but unreadable/invalid.
  * Probe only the exact supported name; zip_open validates archive structure. */
 FILE *probe=fopen("Bejeweled 1.0.ipg","rb");
 if(!probe){
  int missing=errno==ENOENT;
  return asset_notice(missing?NOTICE_NO_IPG:NOTICE_WRONG_IPG,missing?"Bejeweled 1.0.ipg not found beside q2app":"Bejeweled 1.0.ipg could not be opened");
 }
 fclose(probe);
 Zip *z=zip_open("Bejeweled 1.0.ipg");
 if(!z)return asset_notice(NOTICE_WRONG_IPG,"Bejeweled 1.0.ipg has an invalid ZIP directory");
 logf_("IPG directory: %llu ms",(unsigned long long)((now_us()-phase_start)/1000));phase_start=now_us();
 unsigned resource_size=0;uint8_t *resource_data=zip_read(z,"bejeweled_game2.ro",&resource_size);
 int ok=load_scene_with_secondary(z,1,resource_data,resource_size);
 logf_("Board planes: %llu ms",(unsigned long long)((now_us()-phase_start)/1000));phase_start=now_us();
 splash_frame();
 int sprites_ok=original_load(resource_data,resource_size);
 if(!sprites_ok)logf_("Original numeral and message graphics unavailable");
 free(resource_data);
 logf_("Original sprites: %u pixel bytes, %llu ms",original_pixel_bytes(),(unsigned long long)((now_us()-phase_start)/1000));phase_start=now_us();
 splash_frame();
 int gems_ok=gem_init();
 if(ok&&sprites_ok&&gems_ok&&!audio_system){cues_load(z);cues_loaded=1;}
 memory_log("resources loaded, title retained");
 logf_("Audio cues: %u PCM bytes, %llu ms",cues_bytes(),(unsigned long long)((now_us()-phase_start)/1000));phase_start=now_us();
 splash_frame();
 zip_close(z);
 if(!ok||!sprites_ok)return asset_notice(NOTICE_WRONG_IPG,"Original board or message sprites could not be decoded");
 if(!gems_ok)return asset_notice(NOTICE_NO_GEMS,"Missing valid gems.dct or optional gems-cc0.dct");
 effects=state.effects;music=state.music;cue_volume(effects);music_ready=0;
 logf_("Original menu atlas not recovered; using temporary menu fallback");
 splash_finish();
 memory_log("title released");
 Session s={0};unsigned cursor=0,selected=0,touch_origin=64;int touch_x=0,touch_y=0;int armed=0,travel=0,menu_travel=0,dirty=1,menu=1,pause=0,item=0,hints=state.hints,help=0,page=MENU_MAIN,parent=MENU_MAIN,parent_item=0;
 uint64_t last=now_us(),last_memory_log=last;last_checkpoint=last;IdleRedraw redraw={0};
 unsigned menu_wheel_logs=0;
 while(!quit_asked()){
  uint64_t now=now_us();
  if(now-last_memory_log>=60000000u){memory_log("session");last_memory_log=now;}
  int route_now=platform_audio_poll();
  if(route_now!=audio_state){
   audio_state=route_now;dirty=1;
   if(audio_state==AUDIO_GAME){
    if(!cues_loaded){Zip *audio_zip=zip_open("Bejeweled 1.0.ipg");if(audio_zip){cues_load(audio_zip);zip_close(audio_zip);cues_loaded=1;memory_log("audio cues loaded");}}
    music_ready=music_start(music);
   }else music_ready=0;
  }
  if(music_ready&&audio_state==AUDIO_GAME){music_ready=music_tick(music);if(!music_ready)dirty=1;}
  unsigned ms=(unsigned)((now-last)/1000);last+= (uint64_t)ms*1000;
  if(!menu&&!help&&lesson.stage!=TUTORIAL_DONE){int was=s.over;unsigned bonus=s.bonus,idle=s.idle_ms;session_tick(&s,ms);if(idle<HINT_MS&&s.idle_ms>=HINT_MS)dirty=1;if(!was&&s.over){cue(CUE_TIMEUP);cue(CUE_GAMEOVER);checkpoint(&state,&s,hints);dirty=1;}else if(s.action&&bonus>2000&&s.bonus<=2000)cue(CUE_WARNING);}
  int k,a,b,c;
  /* Keep timer/audio polling responsive and stop consuming queued input
   * after firmware asks us to exit. */
  for(unsigned events=0;events<64&&!quit_asked()&&next_event(&k,&a,&b,&c);events++){
   if(k=='v'){dirty=1;continue;}
   if(help){if((k=='k'&&a)||(k=='t'&&a=='u')){help=0;dirty=1;}continue;}
   MenuEntry entries[MENU_MAX_ROWS];int count=(int)menu_entries(entries,page,state.active,hints);
   if(item<0||item>=count)item=0;
   if(k=='w'){
    if(menu){
     int old=item;
     item=menu_wheel(item,(unsigned)count,a,&menu_travel);
     if(item!=old)dirty=1;
     if(menu_wheel_logs<80){
      logf_("Menu wheel: page=%d raw=%d row=%d->%d remainder=%d",page,a,old,item,menu_travel);
      menu_wheel_logs++;
     }
    }else{
     if(a>200)a=200;
     if(a< -200)a=-200;
     travel+=a;
     unsigned old_cursor=cursor;
     while(travel>=5){cursor=(cursor+1)%64;travel-=5;}
     while(travel<=-5){cursor=(cursor+63)%64;travel+=5;}
     if(cursor!=old_cursor)dirty=1;
    }
   }
   int choose=k=='k'&&a&&b==K_CENTRE;
   if(menu&&k=='t'&&a=='u'){int hit=menu_hit((unsigned)count,b,c);if(hit>=0){item=hit;menu_travel=0;choose=1;}}
   if(menu){
    if(k=='k'&&a&&b==K_RETURN){
     menu_travel=0;travel=0;
     if(page==MENU_OPTIONS||page==MENU_VOLUME){page=parent;item=parent_item;travel=0;}
     else if(page==MENU_PAUSE){menu=0;pause=0;page=MENU_MAIN;last=now_us();}
     else {checkpoint(&state,&s,hints);return 0;}
     dirty=1;continue;
    }
    if(k=='k'&&a&&b==K_PREV){item=menu_move(item,(unsigned)count,-1);menu_travel=0;}
    if(k=='k'&&a&&b==K_NEXT){item=menu_move(item,(unsigned)count,1);menu_travel=0;}
    if(k=='p'){item=menu_move(item,(unsigned)count,a?a:b);menu_travel=0;dirty=1;}
    if(choose&&item>=0&&item<count){
     menu_travel=0;travel=0;
     int act=entries[item].action;
     if(act==ACT_MASTER_UP||act==ACT_MASTER_DOWN){int level=platform_volume();if(level>=0)platform_volume_request((unsigned)clampi(level+(act==ACT_MASTER_UP?10:-10),0,100));}
     else if(act==ACT_BRIGHTNESS){platform_dim_set(!platform_dim());}
     else if(act==ACT_EFFECTS){effects=effects==0?64:effects==64?128:effects==128?192:effects==192?256:0;cue_volume(effects);cue(CUE_SELECT);checkpoint(&state,&s,hints);}
     else if(act==ACT_AUDIO_SOURCE){if(platform_audio_select(!audio_system)){audio_system=!audio_system;music_stop();music_ready=0;if(!audio_pref_write(AUDIO_PREF,audio_system))logf_("Audio source preference not saved");}else logf_("System music requires audio=2 firmware");}
     else if(act==ACT_MUSIC){music=music?0:64;if(audio_state==AUDIO_GAME&&!audio_system)music_ready=music_volume(music);checkpoint(&state,&s,hints);}
     else if(act==ACT_EXIT){checkpoint(&state,&s,hints);return 0;}
     else if(act==ACT_HINTS){hints=!hints;checkpoint(&state,&s,hints);}
     else if(act==ACT_HELP){
      if(tutorial_begin(&lesson,&s)){meter_reset();scene_load(1);game_hint(&s.game,&cursor,0);armed=0;travel=0;touch_origin=64;gain_until=0;menu=0;last=now_us();}
     }
     else if(act==ACT_SCORES){char label[128];snprintf(label,sizeof label,"Classic: %llu\nAction: %llu",(unsigned long long)state.best[0],(unsigned long long)state.best[1]);help=1;message("HIGH SCORES",label);}
     else if(act==ACT_CONTINUE){if(pause||state.active){if(!pause){s=state.session;scene_load(s.level);meter_reset();}menu=0;pause=0;page=MENU_MAIN;armed=0;touch_origin=64;last=now_us();last_checkpoint=last;}}
     else if(act==ACT_MAIN){checkpoint(&state,&s,hints);pause=0;page=MENU_MAIN;item=0;}
     else if(act==ACT_VOLUME||act==ACT_OPTIONS){parent=page;parent_item=item;page=act==ACT_VOLUME?MENU_VOLUME:MENU_OPTIONS;item=0;travel=0;}
     else if(act==ACT_BACK){page=parent;item=parent_item;travel=0;}
     else if(act==ACT_CLASSIC||act==ACT_ACTION){if(!session_start(&s,act==ACT_ACTION,(uint32_t)now))return 1;scene_load(1);meter_reset();cursor=0;armed=0;gain_until=0;cue(CUE_GAMESTART);menu=0;pause=0;page=MENU_MAIN;checkpoint(&state,&s,hints);start_effect(&s,cursor);last=now_us();}
    }
    if(choose||(k=='k'&&a&&(b==K_PREV||b==K_NEXT)))dirty=1;
    continue;
   }
   if(lesson.stage!=TUTORIAL_OFF&&((k=='k'&&a&&b==K_RETURN)||lesson.stage==TUTORIAL_DONE||s.over)){
    if((k=='k'&&a&&b==K_RETURN)||choose||(k=='t'&&a=='u'&&(lesson.stage==TUTORIAL_DONE||s.over))){
     tutorial_end(&lesson,&s);meter_reset();scene_load(s.level?s.level:1);menu=1;pause=0;page=MENU_MAIN;item=0;armed=0;travel=0;menu_travel=0;touch_origin=64;gain_until=0;dirty=1;last=now_us();
    }
    continue;
   }
   if(s.over){if(choose||(k=='k'&&a&&b==K_RETURN)){menu=1;pause=0;page=MENU_MAIN;item=0;menu_travel=0;travel=0;dirty=1;}continue;}
   if(k=='t'){
    if(a=='d'){touch_origin=board_touch(b,c,BX,BY,CELL);touch_x=b;touch_y=c;}
    if(a=='u'){
     unsigned target=board_swipe(touch_origin,b-touch_x,c-touch_y,12);
     if(target<64){selected=touch_origin;cursor=target;armed=1;choose=1;}
     else if(touch_origin<64&&(b-touch_x<12&&b-touch_x> -12&&c-touch_y<12&&c-touch_y> -12)){
      unsigned tapped=board_touch(b,c,BX,BY,CELL);
      if(tapped<64){cursor=tapped;choose=1;}
     }
     touch_origin=64;
    }
   }
   if(k=='p'){
    unsigned target=board_neighbor(armed?selected:cursor,a,b);
    if(target<64){cursor=target;choose=armed;dirty=1;}
    touch_origin=64;
   }
   if(k=='k'&&a){
    if(b==K_RETURN){touch_origin=64;if(armed)armed=0;else{menu=1;pause=1;page=MENU_PAUSE;item=0;menu_travel=0;travel=0;checkpoint(&state,&s,hints);}}
    if(b==K_PREV||b==K_NEXT||b==K_PLAY){
     int dx=b==K_PREV?-1:b==K_NEXT?1:0,dy=b==K_PLAY?1:0;
     if(armed){unsigned target=board_neighbor(selected,dx,dy);if(target<64){cursor=target;choose=1;}}
     else if(b!=K_PLAY)cursor=(cursor+(b==K_PREV?63:1))%64;
    }
    dirty=1;
   }
   if(choose&&armed&&selected==cursor){armed=0;choose=0;dirty=1;}
   if(choose){if(armed&&!((selected/8==cursor/8&&(selected+1==cursor||cursor+1==selected))||selected+8==cursor||cursor+8==selected)){selected=cursor;choose=0;cue(CUE_SELECT);dirty=1;}}
   if(choose){if(armed){
    unsigned level=s.level;uint64_t before=s.game.score;
    uint64_t swap_started=now_us();
    int moved=session_swap_frames(&s,selected,cursor,0,animate,&s);
    unsigned before_drain=s.bonus;
    uint64_t elapsed=(now_us()-swap_started)/1000;
    /* The manual specifies a continuing Action countdown. Settle the
     * atomic move first, then charge real animation time; no mid-cascade
     * save or interruption. Start/level overlays remain excluded. */
    session_charge_animation(&s,elapsed>0xffffffffu?0xffffffffu:(unsigned)elapsed);
    tutorial_record(&lesson,moved);
    if(moved==1){gain_points=s.game.score-before;gain_until=now_us()+900000;}
    else if(moved==0)cue(CUE_BAD);
    else logf_("Cascade limit reached; move rolled back");
    if(moved==1||s.over)checkpoint(&state,&s,hints);
    if(s.action&&!s.over&&before_drain>2000&&s.bonus<=2000)cue(CUE_WARNING);
    if(s.level>level&&!s.over){cue(CUE_EXCELLENT);scene_load(s.level);for(int wait=0;wait<16&&!quit_asked();wait++){compose(&s,cursor,0,selected,0);rect(70,112,235,84,0x14143b,215);rect_frame(70,112,235,84,0xdcc8ff,256);if(original_ready()){original_message(fb,187,122,165,256);original_number(fb,187,157,s.level,210);}else {char lev[24];snprintf(lev,sizeof lev,"Level %u",s.level);menu_text(fb,lev,187,145,0xffffff);}sparkle(91,130,3+wait%4,0xffffff,256);sparkle(281,176,3+wait%4,0xffffff,256);present(fb);sleep_us(25000);}}if(s.over){cue(s.action?CUE_TIMEUP:CUE_NO_MOVES);cue(CUE_GAMEOVER);}last=now_us();armed=0;}else{selected=cursor;armed=1;cue(CUE_SELECT);}dirty=1;}
  }
  if(quit_asked())break;
  if(!help){
   if(menu){if(dirty){visual_tick++;menu_draw(item,hints,page,state.active);dirty=0;}redraw.valid=0;}
   else if(s.over||lesson.stage==TUTORIAL_DONE){
    if(dirty){visual_tick++;render(&s,cursor,armed,selected,hints);dirty=0;}redraw.valid=0;
   }else{
    uint64_t draw_now=now_us();meter_update(&s,draw_now);
    unsigned height=hud_meter_height(meter_shown);
    int warning=s.action&&s.bonus<2000,gain=gain_until>draw_now;
    int update=idle_redraw_due(&redraw,draw_now,s.action,height,warning,gain,dirty);
    if(update==REDRAW_FULL){
     visual_tick++;render(&s,cursor,armed,selected,hints);dirty=0;
     idle_redraw_record(&redraw,draw_now,hud_meter_height(meter_shown),warning,gain,1);
    }else if(update==REDRAW_METER){
     render_meter(&s);idle_redraw_record(&redraw,draw_now,height,warning,gain,0);
    }
   }
  }else redraw.valid=0;
  /* Only stable live Action boards need time-only checkpoints. Classic
   * progress, settings, pause, game-over and normal exit already save. */
  if(!menu&&!help&&!s.over&&s.action&&lesson.stage==TUTORIAL_OFF&&now_us()-last_checkpoint>=ACTION_CHECKPOINT_US)
   checkpoint(&state,&s,hints);
  sleep_us(menu||help||s.over?30000:15000);
 }
 tutorial_end(&lesson,&s);
 checkpoint(&state,&s,hints);
 return 0;
}

#ifdef DC_HOST_PREVIEW
int board_notice_preview(unsigned notice){
 if(notice>=NOTICE_COUNT)return 0;
 menu_resource_notice(fb,(ResourceNotice)notice);present(fb);return 1;
}
/* Host-only capture of actual menus, without game assets or saved state. */
int board_menu_preview(unsigned page,unsigned selected,int active){
 if(page>MENU_OPTIONS)return 0;
 MenuEntry entries[MENU_MAX_ROWS];unsigned count=menu_entries(entries,(int)page,active,1);
 if(selected>=count)return 0;
 menu_draw((int)selected,1,(int)page,active);return 1;
}
/* Host-only capture of the actual gameplay renderer. Never changes saves. */
int board_preview(unsigned seed,int action,int capture_move){
 Zip *z=zip_open("Bejeweled 1.0.ipg");if(!z)return 0;
 unsigned n=0;uint8_t *p=zip_read(z,"bejeweled_game2.ro",&n);
 int ok=load_scene_with_secondary(z,1,p,n);
 int sprites_ok=original_load(p,n);
 free(p);zip_close(z);
 if(!ok||!sprites_ok||!gem_init()){original_unload();return 0;}
 Session session;
 if(!session_start(&session,action,seed)){original_unload();return 0;}
 meter_reset();render(&session,0,0,64,0);
 if(capture_move){
  unsigned a,b;Move m;
  if(!game_hint(&session.game,&a,&b)||session_swap_frames(&session,a,b,&m,animate,&session)!=1){original_unload();return 0;}
  render(&session,b,0,64,0);
 }
 original_unload();return 1;
}
#endif
