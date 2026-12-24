/* Challenger Deep's platform layer: the Shanling Q2 under Q2 Pod, as a card game.
 *
 * Q2 Pod (github.com/DiamondBond/q2-pod, docs/internals.md "Card games") forks this binary from
 * Library -> Games when /mnt/mmc/.diamond-crush/q2app holds game=1. While it runs, demo stops painting
 * and the game owns the screen and input:
 *
 *   screen  /dev/fb0: the portrait panel, 320 x 375, 32 bpp, red at bit 16, two pages (320 x 750
 *           virtual). The UI's view is landscape, 375 x 320, the panel turned anticlockwise, so a
 *           view pixel (X, Y) is the panel's row X, column 319 - Y. Frames go to the hidden page,
 *           then FBIOPAN_DISPLAY, as q2video, demo and the other card games do.
 *   input   text datagrams on /tmp/q2-diamond-crush.input.sock: "k d CODE" / "k u CODE", "t d|m|u X Y" (in
 *           the view's 375 x 320 px) and "w N" (the wheel's raw travel, 200 a turn, rising
 *           anticlockwise). Return held 700 ms is Q2 Pod's: it TERMs the game.
 *   sound   audio=1: Q2 Pod stops the music and passes the output as argv[1] (and off the jack the
 *           volume as argv[2]); sound.c plays to it. Play/Pause and Previous/Next come here. */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#include "ps.h"
#include "say.h"
#include "panel.h"
#include "memory_stats.h"
#include "original.h"
#include "card_controls.h"
#include "pad_input.h"

#define VERSION "1.3.0"
#define APP_DIR "/mnt/mmc/.diamond-crush"
#define INPUT_SOCK "/tmp/q2-diamond-crush.input.sock"
#define LOG_FILE "diamond-crush.log"
#define FB_W 320 /* the portrait panel */
#define FB_H 375
#define MIN_AVAIL_MB 24 /* less free than this and it doesn't try */

#define FBIOGET_VSCREENINFO 0x4600
#define FBIOGET_FSCREENINFO 0x4602
#define FBIOPAN_DISPLAY 0x4606

uint64_t now_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)(t.tv_nsec / 1000);
}

void sleep_us(unsigned us) { usleep(us); }

void logf_(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stdout, fmt, ap);
    va_end(ap);
    fputc('\n', stdout);
}

static char dir[256];
const char *app_dir(void) { return dir; }

static volatile sig_atomic_t quit_flag;
int quit_asked(void) { return quit_flag; }
static void on_term(int sig) {
    (void)sig;
    quit_flag = 1;
}

/* ---------------------------------------------------------------------------------------------
 * Screen */

static struct {
    int fd;
    unsigned var[40], fix[17]; /* fb_var_screeninfo, fb_fix_screeninfo */
    unsigned char *mem;
    unsigned line;     /* bytes a panel row */
    unsigned y0; /* demo's page when we started */
    PanelPages pages;
    unsigned long full_updates,partial_updates,pan_failures;
    uint64_t pixels_written;
    int open;
} fbd = { .fd = -1 };

static int fb_open(void) {
    fbd.fd = open("/dev/fb0", O_RDWR | O_CLOEXEC);
    if (fbd.fd < 0 || ioctl(fbd.fd, FBIOGET_VSCREENINFO, fbd.var) || ioctl(fbd.fd, FBIOGET_FSCREENINFO, fbd.fix))
        return 0;
    fbd.line = fbd.fix[11];
    /* the Q2's panel, or nothing: xres, yres, yres_virtual, bpp, red's offset */
    if (fbd.var[0] != FB_W || fbd.var[1] != FB_H || fbd.var[3] < 2 * FB_H || fbd.var[6] != 32 ||
        fbd.var[8] != 16 || fbd.var[4] != 0 || (fbd.var[5] != 0 && fbd.var[5] != FB_H) ||
        fbd.line < FB_W * 4 || fbd.line % 4 || fbd.line > fbd.fix[5] / (2 * FB_H))
        return 0;
    fbd.mem = mmap(0, fbd.fix[5], PROT_READ | PROT_WRITE, MAP_SHARED, fbd.fd, 0);
    if (fbd.mem == MAP_FAILED) return 0;
    fbd.y0 = fbd.var[5];
    panel_pages_reset(&fbd.pages,fbd.y0/FB_H);
    fbd.open = 1;
    return 1;
}

/* view (X, Y) is panel row X, column 319 - Y: each panel row is one view column, written in order */
void present_region(const uint32_t *frame,unsigned x0,unsigned y0,unsigned x1,unsigned y1) {
    if (!fbd.open) return;
    PanelRect changed={x0,y0,x1,y1};
    if(panel_rect_empty(changed)||x1>VIEW_W||y1>VIEW_H)return;
    PanelRect damage=panel_pages_prepare(&fbd.pages,changed);
    unsigned back=(fbd.pages.front^1)*FB_H;
    unsigned char *page=fbd.mem+back*fbd.line;
    panel_rotate_region((uint32_t *)page,fbd.line/4,frame,damage);
    unsigned pixels=(damage.x1-damage.x0)*(damage.y1-damage.y0);
    fbd.pixels_written+=pixels;
    if(pixels==VIEW_W*VIEW_H)fbd.full_updates++;else fbd.partial_updates++;
    fbd.var[5]=back;
    if(!ioctl(fbd.fd,FBIOPAN_DISPLAY,fbd.var)){
        panel_pages_commit(&fbd.pages);
    }else{
        fbd.pan_failures++;
        logf_("Framebuffer pan failed (errno %d); invalidating both page caches",errno);
        if(ioctl(fbd.fd,FBIOGET_VSCREENINFO,fbd.var)||fbd.var[4]!=0||
           (fbd.var[5]!=0&&fbd.var[5]!=FB_H)){
            quit_flag=1;return;
        }
        panel_pages_reset(&fbd.pages,fbd.var[5]/FB_H);
    }
}
void present(const uint32_t *frame){present_region(frame,0,0,VIEW_W,VIEW_H);}

static void fb_close(void) {
    if (!fbd.open) return;
    if (fbd.var[5] != fbd.y0) fbd.var[5] = fbd.y0, ioctl(fbd.fd, FBIOPAN_DISPLAY, fbd.var);
    logf_("Framebuffer: full %lu partial %lu failed pans %lu, %llu pixels written",fbd.full_updates,fbd.partial_updates,fbd.pan_failures,(unsigned long long)fbd.pixels_written);
    munmap(fbd.mem, fbd.fix[5]);
    close(fbd.fd); fbd.fd = -1;
    fbd.open = 0; /* demo repaints the whole screen once we have gone */
}

/* ---------------------------------------------------------------------------------------------
 * Messages: a 5 x 7 font, for errors and the start-up screen, before the game's fonts load. */

static const char glyph_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:;!?'-/()_\"=+%";
static const unsigned char glyphs[][7] = {
    { 14, 17, 17, 31, 17, 17, 17 }, { 30, 17, 17, 30, 17, 17, 30 }, { 14, 17, 16, 16, 16, 17, 14 },
    { 30, 17, 17, 17, 17, 17, 30 }, { 31, 16, 16, 30, 16, 16, 31 }, { 31, 16, 16, 30, 16, 16, 16 },
    { 14, 17, 16, 23, 17, 17, 15 }, { 17, 17, 17, 31, 17, 17, 17 }, { 14, 4, 4, 4, 4, 4, 14 },
    { 7, 2, 2, 2, 2, 18, 12 },      { 17, 18, 20, 24, 20, 18, 17 }, { 16, 16, 16, 16, 16, 16, 31 },
    { 17, 27, 21, 21, 17, 17, 17 }, { 17, 17, 25, 21, 19, 17, 17 }, { 14, 17, 17, 17, 17, 17, 14 },
    { 30, 17, 17, 30, 16, 16, 16 }, { 14, 17, 17, 17, 21, 18, 13 }, { 30, 17, 17, 30, 20, 18, 17 },
    { 15, 16, 16, 14, 1, 1, 30 },   { 31, 4, 4, 4, 4, 4, 4 },       { 17, 17, 17, 17, 17, 17, 14 },
    { 17, 17, 17, 17, 17, 10, 4 },  { 17, 17, 17, 21, 21, 21, 10 }, { 17, 17, 10, 4, 10, 17, 17 },
    { 17, 17, 10, 4, 4, 4, 4 },     { 31, 1, 2, 4, 8, 16, 31 },     { 14, 17, 19, 21, 25, 17, 14 },
    { 4, 12, 4, 4, 4, 4, 14 },      { 14, 17, 1, 2, 4, 8, 31 },     { 31, 2, 4, 2, 1, 17, 14 },
    { 2, 6, 10, 18, 31, 2, 2 },     { 31, 16, 30, 1, 1, 17, 14 },   { 6, 8, 16, 30, 17, 17, 14 },
    { 31, 1, 2, 4, 8, 8, 8 },       { 14, 17, 17, 14, 17, 17, 14 }, { 14, 17, 17, 15, 1, 2, 12 },
    { 0, 0, 0, 0, 0, 12, 12 },      { 0, 0, 0, 0, 12, 4, 8 },       { 0, 12, 12, 0, 12, 12, 0 },
    { 0, 12, 12, 0, 12, 4, 8 },     { 4, 4, 4, 4, 4, 0, 4 },        { 14, 17, 1, 2, 4, 0, 4 },
    { 4, 4, 8, 0, 0, 0, 0 },        { 0, 0, 0, 31, 0, 0, 0 },       { 1, 1, 2, 4, 8, 16, 16 },
    { 2, 4, 8, 8, 8, 4, 2 },        { 8, 4, 2, 2, 2, 4, 8 },        { 0, 0, 0, 0, 0, 0, 31 },
    { 10, 10, 0, 0, 0, 0, 0 },      { 0, 0, 31, 0, 31, 0, 0 },      { 0, 4, 4, 31, 4, 4, 0 },
    { 24, 25, 2, 4, 8, 19, 3 },
};

static void draw_char(unsigned *dst, int x, int y, char ch, unsigned colour) {
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    const char *at = strchr(glyph_chars, ch);
    if (!at || !ch) return;
    const unsigned char *g = glyphs[at - glyph_chars];
    for (int r = 0; r < 7; ++r)
        for (int c = 0; c < 5; ++c)
            if (g[r] >> (4 - c) & 1 && x + c >= 0 && x + c < VIEW_W && y + r >= 0 && y + r < VIEW_H)
                dst[(y + r) * VIEW_W + x + c] = colour;
}

/* Draw a readable scaled label on the game's own themed framebuffer. */
void ui_label(const char *s,int cx,int y,int scale,uint32_t color){
 int x=cx-(int)strlen(s)*6*scale/2;
 for(;*s;s++,x+=6*scale){
  char ch=*s;if(ch>='a'&&ch<='z')ch=(char)(ch-'a'+'A');
  const char *at=strchr(glyph_chars,ch);if(!at)continue;
  const unsigned char *g=glyphs[at-glyph_chars];
  for(int row=0;row<7;row++)for(int col=0;col<5;col++)if(g[row]>>(4-col)&1){
   rect(x+col*scale+1,y+row*scale+1,scale,scale,0x100b07,256);
   rect(x+col*scale,y+row*scale,scale,scale,color,256);
  }
 }
}

/* title, then body word-wrapped, onto a black view-sized frame, clear of the corners */
static void text_frame(unsigned *dst, const char *title, const char *body) {
    enum { X0 = 40, COLS = (VIEW_W - 2 * X0) / 6, LINE = 10 };
    memset(dst, 0, VIEW_W * VIEW_H * 4);
    int y = 40;
    for (int i = 0; title[i] && i < COLS; ++i) draw_char(dst, X0 + 6 * i, y, title[i], 0xffff6ab4u);
    y += 2 * LINE;
    const char *p = body;
    while (*p && y < VIEW_H - 40) {
        while (*p == ' ') ++p;
        int n = 0, cut = -1;
        while (p[n] && p[n] != '\n' && n < COLS) {
            if (p[n] == ' ') cut = n;
            ++n;
        }
        if (p[n] && p[n] != '\n' && cut > 0) n = cut;
        for (int i = 0; i < n; ++i) draw_char(dst, X0 + 6 * i, y, p[i], 0xffd0d0d8u);
        p += n;
        if (*p == '\n') ++p;
        y += LINE;
    }
}

void message(const char *title, const char *body) {
    static uint32_t frame[VIEW_W * VIEW_H];
    if (q2l_on()) {   /* the body's lines, translated, in the middle */
        char line[192];
        memset(frame, 0, sizeof frame);
        say(frame, VIEW_W, VIEW_H, title, VIEW_W / 2, 100, 15, 330, 0xff6ab4, 0xffffffff);
        for (int y = 140; *body && y < VIEW_H - 40; y += 24) {
            const char *end = strchr(body, '\n');
            size_t n = end ? (size_t)(end - body) : strlen(body);
            snprintf(line, sizeof line, "%.*s", (int)n, body);
            say(frame, VIEW_W, VIEW_H, line, VIEW_W / 2, y, 15, 350, 0xd0d0d8, 0xffffffff);
            body += n + !!end;
        }
    } else text_frame((unsigned *)frame, title, body);
    present(frame);
    present(frame); /* both pages */
}

/* ---------------------------------------------------------------------------------------------
 * Input */

static int sock = -1,pad_sock=-1;
static PadState pad_state;
static int prefer_pad;
#define VOLUME_PATH "/tmp/q2-diamond-crush.volume"
#define DIM_PATH "/tmp/q2-diamond-crush.dim"
#define AUDIO_PATH "/tmp/q2-diamond-crush.audio"
static AudioRoute route;
static int legacy_audio;
static uint64_t route_poll_at;
static int native_volume=-1;
int platform_volume(void){return native_volume;}
int platform_volume_request(unsigned level){return native_volume>=0&&level<=100&&card_volume_write(VOLUME_PATH,(int)level);}
int platform_dim(void){return access(DIM_PATH,0)==0;}
int platform_dim_set(int dim){return card_dim_write(DIM_PATH,dim);}
static int route_request(void *ctx,int game){(void)ctx;return audio_request_write(AUDIO_PATH,game);}
static int route_reply(void *ctx,char device[32],char arg[5]){(void)ctx;return audio_reply_read(AUDIO_PATH,device,arg);}
static int route_start(void *ctx,const char *device,const char *arg){
 (void)ctx;snd_start(device,*arg?arg:0);return snd_on();
}
static int route_status(void *ctx){(void)ctx;return snd_status();}
static int route_stop(void *ctx){(void)ctx;return snd_shutdown();}
static const AudioRouteOps route_ops={route_request,route_reply,route_start,route_status,route_stop};
int platform_audio_select(int system){
 if(legacy_audio)return !system; /* older audio=1 launch cannot yield at runtime */
 audio_route_want(&route,!system);return 1;
}
int platform_audio_state(void){
 if(legacy_audio){int s=snd_status();return s>0?AUDIO_GAME:s==0?AUDIO_SWITCHING:AUDIO_ERROR;}
 return audio_route_status(&route);
}
int platform_audio_poll(void){
 if(legacy_audio)return platform_audio_state();
 uint64_t now=now_us();
 if(now>=route_poll_at){
  int old=route.state;route_poll_at=now+100000;
  audio_route_tick(&route,&route_ops,0,now);
  if(old!=route.state){
   logf_("Audio route: %d -> %d",old,route.state);
   if(route.state==ROUTE_OPEN)card_volume_write(VOLUME_PATH,-1);
   if(route.state==ROUTE_CLOSE||route.state==ROUTE_RETURN){native_volume=-1;unlink(VOLUME_PATH);}
  }
 }
 return platform_audio_state();
}


static int native_event(int *kind, int *a, int *b, int *c) {
    char m[64], ch = 0;
    ssize_t n;
    for(unsigned i=0;i<16&&sock>=0&&(n=recv(sock,m,sizeof m-1,MSG_DONTWAIT))>0;i++){
        m[n] = 0;
        unsigned level;char arg[5];
        if(card_volume_parse(m,&level,arg)){
            if(!legacy_audio&&route.state!=ROUTE_OPEN&&route.state!=ROUTE_GAME)continue;
            native_volume=(int)level;snd_system_volume(arg[0]?arg:0);
            *kind='v';*a=(int)level;*b=*c=0;return 1;
        }
        int x = 0, y = 0;
        if (sscanf(m, "k %c %d", &ch, &x) == 2 && (ch == 'd' || ch == 'u')) {
            *kind = 'k', *a = ch == 'd', *b = x, *c = 0;
            return 1;
        }
        if (sscanf(m, "t %c %d %d", &ch, &x, &y) == 3 && (ch == 'd' || ch == 'm' || ch == 'u')) {
            *kind = 't', *a = ch, *b = x, *c = y;
            return 1;
        }
        if (sscanf(m, "w %d", &x) == 1) {
            *kind = 'w', *a = x, *b = *c = 0;
            return 1;
        }
    }
    return 0;
}

static int controller_event(int *kind,int *a,int *b,int *c){
    PadEvent e;
    if(!pad_socket_event(pad_sock,&pad_state,&e))return 0;
    *kind=e.kind;*a=e.a;*b=e.b;*c=e.c;return 1;
}
int next_event(int *kind,int *a,int *b,int *c){
    if(prefer_pad&&controller_event(kind,a,b,c)){prefer_pad=0;return 1;}
    if(native_event(kind,a,b,c)){prefer_pad=1;return 1;}
    if(controller_event(kind,a,b,c)){prefer_pad=0;return 1;}
    return 0;
}
static int input_open(void) {
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof addr);
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, INPUT_SOCK);
    sock = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    unlink(INPUT_SOCK);
    if(sock<0||bind(sock,(const struct sockaddr *)&addr,sizeof addr))return 0;
    pad_sock=pad_socket_open(DC_PAD_PATH);
    if(pad_sock>=0)logf_("Devices controller feed listening at %s",DC_PAD_PATH);
    else logf_("Devices feed unavailable; native wheel/touch and mapped controller keys remain available");
    return 1;
}

/* ---------------------------------------------------------------------------------------------
 * Start and end */

static void cleanup(void) {
    
    platform_dim_set(0);unlink(VOLUME_PATH);
    original_unload();
    int closed=snd_shutdown();
    if(closed){
        if(!legacy_audio&&route.state!=ROUTE_SYSTEM){
            char device[32],arg[5];
            /* WAIT usually already has a pending music request. Only replace
             * it if firmware overwrote it with a late grant. */
            if(route.state!=ROUTE_WAIT||audio_reply_read(AUDIO_PATH,device,arg)==AUDIO_REPLY_READY)
                audio_request_write(AUDIO_PATH,0);
        }
        void music_stop(void);music_stop();
        void cues_free(void);cues_free();
    }else logf_("Mixer still closing; firmware will restore audio after process exit");
    pad_socket_close(pad_sock,DC_PAD_PATH);pad_sock=-1;
    fb_close();
    if (sock >= 0) close(sock), sock = -1, unlink(INPUT_SOCK);
}

/* /proc/meminfo's MemAvailable in KB; -1 unknown */
static long mem_available_kb(void) {
    FILE *f = fopen("/proc/meminfo", "r");
    char line[96];
    long kb = -1;
    while (f && fgets(line, sizeof line, f))
        if (sscanf(line, "MemAvailable: %ld", &kb) == 1) break;
    if (f) fclose(f);
    return kb;
}

int main(int argc, char **argv) {
    signal(SIGTERM, on_term);
    signal(SIGINT, on_term);
    signal(SIGHUP, on_term);
    signal(SIGPIPE, SIG_IGN);

    snprintf(dir, sizeof dir, "%s", argv[0]);
    char *slash = strrchr(dir, '/');
    if (slash) *slash = 0;
    else if (getenv("Q2_APP_DIR") && *getenv("Q2_APP_DIR"))   /* Q2 Pod 2.x: .<id> or .q2/apps/<id> */
        snprintf(dir, sizeof dir, "%s", getenv("Q2_APP_DIR"));
    else snprintf(dir, sizeof dir, "%s", APP_DIR);
    if (chdir(dir)) { perror("App directory"); return 1; }
    if (freopen(LOG_FILE, "w", stdout)) setvbuf(stdout, 0, _IONBF, 0);
    if (freopen(LOG_FILE, "a", stderr)) setvbuf(stderr, 0, _IONBF, 0);
    printf("diamond-crush %s: started in %s, sound %s %s\n", VERSION, dir, argc > 1 ? argv[1] : "-",
           argc > 2 ? argv[2] : "-");

    say_init();
    if (!fb_open()) {
        fprintf(stderr, "No Q2 framebuffer: fd %d, %u x %u, virtual %u, %u bpp, red at %u, line %u, "
                        "%u bytes (errno %d)\n", fbd.fd, fbd.var[0], fbd.var[1], fbd.var[3], fbd.var[6],
                fbd.var[8], fbd.fix[11], fbd.fix[5], errno);
        return 1;
    }
    if (!input_open()) { fprintf(stderr, "No input socket at %s (errno %d)\n", INPUT_SOCK, errno); cleanup(); return 1; }
    /* If memory runs out, the kernel should end the game, never Q2 Pod (demo) */
    FILE *oom = fopen("/proc/self/oom_score_adj", "w");
    if (oom) fputs("1000", oom), fclose(oom);
    long avail = mem_available_kb();
    printf("MemAvailable: %ld KB\n", avail);
    if (avail >= 0 && avail < MIN_AVAIL_MB * 1024) {
        char body[320];
        snprintf(body, sizeof body, "The game needs about %d MB of free memory and only %ld MB is free now.\n\n"
                 "Stop other card apps (Streaming) and try again.", MIN_AVAIL_MB, avail / 1024);
        message("NOT ENOUGH MEMORY", q2l_on() ? "Close other apps and try again." : body);
        for (int i = 0; i < 600 && !quit_flag; ++i) usleep(50000);
        cleanup();
        return 0;
    }
    uint32_t *black = calloc(VIEW_W * VIEW_H, 4); /* both pages black until the game's picture */
    if (black) present(black), present(black), free(black);
    

    legacy_audio=argc>1&&argv[1][0]&&strcmp(argv[1],"-");
    if(legacy_audio){snd_start(argv[1],argc>2?argv[2]:0);if(snd_on())card_volume_write(VOLUME_PATH,-1);}
    /* audio=2 launch has no arguments; wait for an explicit firmware grant. */
    memory_log("before resources");
    uint64_t t0 = now_us();
    int status = game_main();
    memory_log("session end");
    printf("Ended after %llu s\n", (unsigned long long)((now_us() - t0) / 1000000));
    cleanup();
    memory_log("after cleanup");
    return status;
}
