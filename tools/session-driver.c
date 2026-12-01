/* Host-only integration test: production game_main, synthetic platform.
 * Only runs in a temporary fixture directory, never a player's card. */
#include "ps.h"
#include "save.h"
#include "menu.h"
#include "board_layout.h"
#include "panel.h"
#include "cues.h"
#include "original.h"
#include "title.h"
#include "memory_stats.h"
#include "pad_input.h"
#include <assert.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct {uint64_t at;int k,a,b,c;} Event;
enum { LONG_MOVES=96 };
static Event events[2*LONG_MOVES+16];
static unsigned event_count,event_at,full_frames,partial_frames,notices;
static uint32_t expected_notice[VIEW_W*VIEW_H];
static unsigned audio_calls,game_requests,system_requests;
static int wanted_system=1,dimmed,scenario;
static uint64_t clock_us=1000000,stop_at;
static uint32_t last_frame[VIEW_W*VIEW_H],pages[2][VIEW_W*VIEW_H],reference[VIEW_W*VIEW_H];
static PanelPages panel;
static int seen_frame,checked_autosave;
static const char *save_path="diamond-save.dat";
uint64_t now_us(void){return clock_us;}
void sleep_us(unsigned us){clock_us+=us;}
int quit_asked(void){
 if(clock_us<stop_at)return 0;
 if(scenario==1&&!checked_autosave){
  Save s={0};
  assert(save_read(save_path,&s)==SAVE_PRIMARY&&s.active&&s.session.action);
  assert(s.session.bonus<6600&&s.session.bonus>6300);
  checked_autosave=1;
 }
 return 1;
}
int next_event(int *k,int *a,int *b,int *c){
 if(event_at>=event_count||events[event_at].at>clock_us)return 0;
 Event e=events[event_at++];*k=e.k;*a=e.a;*b=e.b;*c=e.c;return 1;
}
const char *app_dir(void){return ".";}
void logf_(const char *fmt,...){va_list ap;va_start(ap,fmt);vfprintf(stderr,fmt,ap);va_end(ap);fputc('\n',stderr);}
void message(const char *a,const char *b){notices++;logf_("%s: %s",a,b);}
static void update(const uint32_t *frame,PanelRect changed){
 unsigned back=panel.front^1;
 PanelRect damage=panel_pages_prepare(&panel,changed);
 panel_rotate_region(pages[back],VIEW_H,frame,damage);
 panel_pages_commit(&panel);
 panel_rotate(reference,VIEW_H,frame);
 assert(!memcmp(reference,pages[back],sizeof reference));
 memcpy(last_frame,frame,sizeof last_frame);seen_frame=1;
}
void present(const uint32_t *frame){full_frames++;update(frame,panel_rect_full());}
void present_region(const uint32_t *frame,unsigned x0,unsigned y0,unsigned x1,unsigned y1){
 assert(seen_frame&&x0<x1&&y0<y1&&x1<=VIEW_W&&y1<=VIEW_H);
 /* A partial update must not silently change any pixels outside its region. */
 for(unsigned y=0;y<VIEW_H;y++)for(unsigned x=0;x<VIEW_W;x++)
  if(x<x0||x>=x1||y<y0||y>=y1)assert(frame[y*VIEW_W+x]==last_frame[y*VIEW_W+x]);
 partial_frames++;update(frame,(PanelRect){x0,y0,x1,y1});
}
int platform_volume(void){return wanted_system?-1:50;}
int platform_volume_request(unsigned level){return level<=100&&!wanted_system;}
int platform_dim(void){return dimmed;}
int platform_dim_set(int dim){dimmed=!!dim;return 1;}
int platform_audio_select(int system){audio_calls++;wanted_system=!!system;if(system)system_requests++;else game_requests++;return 1;}
int platform_audio_poll(void){return wanted_system?AUDIO_SYSTEM:AUDIO_GAME;}
int platform_audio_state(void){return platform_audio_poll();}
int snd_on(void){return !wanted_system;}
int snd_play(const Sound *s,int v,int p,int l){(void)s;(void)v;(void)p;(void)l;return -1;}
void snd_stop_all(void){}
void snd_stop(int c){(void)c;}
int snd_music(const Sound *s,int v){(void)s;(void)v;return -1;}
int snd_music_file(const char *path,int vol,unsigned rate,unsigned channels){(void)path;(void)vol;(void)rate;(void)channels;return -1;}
void snd_set(int c,int v,int p){(void)c;(void)v;(void)p;}
int snd_active(int c){(void)c;return 0;}
static void add(uint64_t at,int k,int a,int b,int c){
 assert(event_count<sizeof events/sizeof events[0]);
 assert(!event_count||at>=events[event_count-1].at);
 events[event_count++]=(Event){at,k,a,b,c};
}
static void key(uint64_t at,int code){add(at,'k',1,code,0);}
static void touch(uint64_t at,int type,unsigned cell){
 int x=BOARD_X+(int)(cell%8)*BOARD_CELL+BOARD_CELL/2;
 int y=BOARD_Y+(int)(cell/8)*BOARD_CELL+BOARD_CELL/2;
 add(at,'t',type,x,y);
}
static void tap_row(uint64_t at,unsigned count,unsigned row){
 add(at,'t','u',MENU_CENTER,menu_row_y(count,row)+10);
}
static void same_board(const Game *a,const Game *b){
 assert(a->score==b->score&&a->rng==b->rng&&!memcmp(a->cell,b->cell,64));
}
/* Choose a deterministic board that survives the complete test. */
static unsigned long_seed(void){
 for(unsigned seed=1;seed<=256;seed++){
  Session s;assert(session_start(&s,0,seed));
  unsigned i;
  for(i=0;i<LONG_MOVES&&!s.over;i++){
   unsigned a,b;assert(game_hint(&s.game,&a,&b));
   assert(session_swap(&s,a,b,0)==1);
  }
  if(i==LONG_MOVES&&!s.over&&s.level>=3)return seed;
 }
 assert(!"no long-session fixture seed");return 0;
}
int main(int argc,char **argv){
 if(argc!=3||chdir(argv[1])||access(".dc-session-fixture",F_OK)||!access(save_path,F_OK)||!access("diamond-save.dat.bak",F_OK)||!access("audio-source.cfg",F_OK)){
  fprintf(stderr,"Refusing to run outside a fresh synthetic test fixture\n");return 2;
 }
 scenario=atoi(argv[2]);assert(scenario>=0&&scenario<=8);
 panel_pages_reset(&panel,0);
 Save initial={.active=1,.hints=1,.effects=192,.music=64,.best={0,0}},after={0};
 assert(session_start(&initial.session,scenario==1,scenario==3?long_seed():42));
 assert(save_write(save_path,&initial));
 assert(audio_pref_write("audio-source.cfg",1));
 Session expected=initial.session;
 if(scenario==0){
  /* Recover a valid backup with deliberately corrupted newer primary. */
  Save newer=initial;newer.session.game.score=100;
  assert(save_write(save_path,&newer));
  FILE *f=fopen(save_path,"r+b");assert(f&&fputc('X',f)!=EOF&&!fclose(f));
  unsigned a,b;assert(game_hint(&expected.game,&a,&b));
  assert(session_swap(&expected,a,b,0)==1);
  key(2000000,K_CENTRE); /* Continue recovered session. */
  touch(2200000,'d',a);touch(2250000,'u',b);
  key(5000000,K_RETURN); /* Pause. */
  add(5070000,'w',28,0,0); /* Select Volume from Resume. */
  add(5100000,'w',28,0,0); /* Select Options. */
  key(5200000,K_CENTRE);
  key(5400000,K_CENTRE); /* System -> Game. */
  key(5700000,K_CENTRE); /* Game -> System. */
  key(6000000,K_RETURN); /* Back restores Options. */
  key(6200000,K_CENTRE); /* Re-enter Options. */
  tap_row(6400000,6,1); /* Game Music off. */
  key(6600000,K_RETURN);
  key(6800000,K_RETURN); /* Resume from pause. */
  stop_at=7500000; /* Simulated SIGTERM. */
 }else if(scenario==1){
  key(2000000,K_CENTRE);
  stop_at=14000000; /* Observe 10s autosave before forced exit. */
 }else if(scenario==2){
  /* Both external atlases are corrupt: embedded fallback must still play. */
  FILE *bad=fopen("gems.dct","wb");assert(bad&&fputs("bad",bad)>=0&&!fclose(bad));
  bad=fopen("gems-cc0.dct","wb");assert(bad&&fputs("bad",bad)>=0&&!fclose(bad));
  unsigned a,b;assert(game_hint(&expected.game,&a,&b));
  assert(session_swap(&expected,a,b,0)==1);
  key(2000000,K_CENTRE);
  touch(2200000,'d',a);touch(2250000,'u',b);
  stop_at=6000000;
 }else if(scenario==5){
  /* Main menu: reverse at first row must not select Exit; coalesced
   * reports move one row; fragmented travel makes exactly one step.
   * Navigate Continue->Classic->Action->Volume->Options, change hints,
   * return to the same Options row, reverse to Continue and resume. */
  add(2000000,'w',-28,0,0);
  add(2100000,'w',28,0,0);
  add(2200000,'w',16,0,0);
  add(2300000,'w',12,0,0);
  add(2400000,'w',28,0,0);
  add(2500000,'w',28,0,0);
  key(2600000,K_CENTRE);
  tap_row(2700000,6,4);
  key(2800000,K_RETURN);
  add(2900000,'w',-28,0,0);
  add(3000000,'w',-28,0,0);
  add(3100000,'w',-28,0,0);
  add(3200000,'w',-28,0,0);
  key(3300000,K_CENTRE);
  /* Verify Continue really entered the board, not merely that the
   * settings checkpoint survived while still in the menu. */
  unsigned a,b;assert(game_hint(&expected.game,&a,&b));
  assert(session_swap(&expected,a,b,0)==1);
  touch(3500000,'d',a);touch(3550000,'u',b);
  stop_at=6500000;
 }else if(scenario==4){
  unsigned a,b;assert(game_hint(&expected.game,&a,&b));
  key(2000000,K_CENTRE); /* Continue */
  uint64_t at=2200000;
  /* Feed directional events produced by the real parser and edge mapper. */
  PadState pad={0};PadReport report;PadEvent e;
  unsigned buttons[18],n=0;
  for(unsigned i=0;i<a/8;i++)buttons[n++]=PAD_DOWN;
  for(unsigned i=0;i<a%8;i++)buttons[n++]=PAD_RIGHT;
  buttons[n++]=PAD_A;
  buttons[n++]=b==a+8?PAD_DOWN:a==b+8?PAD_UP:b==a+1?PAD_RIGHT:PAD_LEFT;
  for(unsigned i=0;i<n;i++){
   char line[64];snprintf(line,sizeof line,"p %x 0 0 0 0 0 0",buttons[i]);
   assert(pad_parse(line,strlen(line),&report)&&pad_event(&pad,&report,&e));
   add(at,e.kind,e.a,e.b,e.c);at+=90000;
   assert(pad_parse("p 0 0 0 0 0 0 0",strlen("p 0 0 0 0 0 0 0"),&report)&&!pad_event(&pad,&report,&e));
  }
  assert(session_swap(&expected,a,b,0)==1);
  stop_at=at+3500000;
 }else if(scenario==3){
  key(2000000,K_CENTRE);
  for(unsigned i=0;i<LONG_MOVES;i++){
   unsigned a,b;assert(game_hint(&expected.game,&a,&b));
   uint64_t at=2200000u+(uint64_t)i*3000000u;
   touch(at,'d',a);touch(at+50000,'u',b);
   assert(session_swap(&expected,a,b,0)==1&&!expected.over);
  }
  stop_at=2200000u+(uint64_t)LONG_MOVES*3000000u+15000000u;
 }else{
  ResourceNotice notice=NOTICE_WRONG_IPG;
  if(scenario==6){assert(!unlink("Bejeweled 1.0.ipg"));notice=NOTICE_NO_IPG;}
  else if(scenario==7){
   FILE *bad=fopen("Bejeweled 1.0.ipg","wb");assert(bad);
   assert(fputs("not a zip",bad)>=0&&!fclose(bad));notice=NOTICE_WRONG_IPG;
  }else{
   /* Valid ZIP with wrong/missing RO members, prepared by Python fixture. */
   notice=NOTICE_WRONG_IPG;
  }
  menu_resource_notice(expected_notice,notice);
  key(2000000,scenario==6?K_CENTRE:K_RETURN);
  stop_at=3000000;
 }
 memory_log("host fixture start");
 int rc=game_main();
 memory_log("host fixture end");
 assert(event_at==event_count);
 assert(save_read(save_path,&after)==SAVE_PRIMARY);
 if(scenario==0){
  assert(rc==0&&after.active&&!after.session.action);
  same_board(&after.session.game,&expected.game);
  assert(after.best[0]==expected.game.score&&after.music==0&&after.hints==1);
  assert(audio_calls==3&&game_requests==1&&system_requests==2&&audio_pref_read("audio-source.cfg"));
  assert(full_frames>30);
 }else if(scenario==1){
  assert(rc==0&&checked_autosave&&after.active&&after.session.action);
  same_board(&after.session.game,&initial.session.game);
  assert(after.session.bonus<6400&&after.session.bonus>6100);
  assert(full_frames>30&&partial_frames>0);
 }else if(scenario==5){
  assert(rc==0&&after.active&&!after.session.action&&after.hints==0);
  same_board(&after.session.game,&expected.game);
  assert(after.best[0]==expected.game.score&&after.music==64&&after.effects==192&&audio_calls==1);
 }else if(scenario==4||scenario==2){
  assert(rc==0&&after.active&&!after.session.action);
  same_board(&after.session.game,&expected.game);
  assert(after.best[0]==expected.game.score);
 }else if(scenario==3){
  assert(rc==0&&after.active&&!after.session.action);
  same_board(&after.session.game,&expected.game);
  assert(after.session.level==expected.level&&after.session.bonus==expected.bonus&&after.best[0]==expected.game.score);
  assert(full_frames>LONG_MOVES*20);
  printf("Long Classic: %u moves, level %u, %llu simulated seconds\n",LONG_MOVES,after.session.level,(unsigned long long)(clock_us/1000000u));
 }else{
  assert(rc!=0&&after.active&&notices==0&&seen_frame);
  assert(!memcmp(last_frame,expected_notice,sizeof last_frame));
  same_board(&after.session.game,&initial.session.game);
  assert(after.session.bonus==initial.session.bonus&&after.music==64&&after.effects==192);
  assert(access("diamond-save.dat.bak",F_OK)!=0);
 }
 original_unload();title_unload();cues_free();assert(!original_pixel_bytes()&&!cues_bytes());
 printf("Session scenario %d: passed; %u full / %u partial frames, %u input events, %u audio selections\n",scenario,full_frames,partial_frames,event_at,audio_calls);
 return 0;
}
