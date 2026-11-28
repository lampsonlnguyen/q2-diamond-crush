/* Challenger Deep's sound: the game's original PCM and legacy 8-bit music mixed here and played through ALSA, the way
 * Q2 Pod's own q2video plays and q2-doom does (patch/video.c sound_open, docs/librespot.md):
 *
 *   - Q2 Pod passes the output as argv[1]: "plughw:0,0" (the headphone DAC), "plug:bluealsa" or
 *     "usb" (the USB-Audio card in /proc/asound/cards), and off the jack argv[2], the volume:
 *     "NN" (0-100, applied here as hciplayer's Bluetooth curve) or "hNN" (the DAC applies it).
 *   - hciplayer lets go of the PCM a moment after Q2 Pod stops it, so the open is retried (2 s on
 *     the jack, 5 s elsewhere, and set_params again while bluealsa answers EBUSY).
 *   - On the jack, the DAC's PCM mode and mute are cleared through /dev/shanling_dac after the
 *     open, and the mute set again on close, as hciplayer leaves a stopped DAC.
 *   - Mono Audio and Swap L/R follow /tmp/q2mono and /tmp/q2swap.
 *
 * The device is opened on the mixer thread, so the game starts drawing while it waits. */
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#include "ps.h"
#include "pcm.h"
#include "pcm_stream.h"

#define RATE 44100
#define CHUNK 256 /* frames a write, about 6 ms */
#define CHANNELS 16
#define LATENCY_JACK 60000
#define LATENCY_OTHER 200000 /* Bluetooth needs the slack, as q2video gives it */
#define DAC "/dev/shanling_dac"
#define DAC_PCM 0xc0044d1bu
#define DAC_MUTE 0xc0044d1fu
#define MONO_FILE "/tmp/q2mono"
#define SWAP_FILE "/tmp/q2swap"

/* alsa-lib, as q2video declares it */
int snd_pcm_open(void **, const char *, int, int), snd_pcm_close(void *), snd_pcm_drop(void *);
int snd_pcm_set_params(void *, int, int, unsigned, unsigned, int, unsigned);
int snd_pcm_recover(void *, int, int);
long snd_pcm_writei(void *, const void *, unsigned long);
const char *snd_strerror(int);
int pthread_timedjoin_np(pthread_t, void **, const struct timespec *);

static struct {
    const uint8_t *data;
    unsigned len, step, channels;
    uint64_t pos; /* pos and step 16.16 */
    int left, right;         /* 0-256 */
    int loop;
} chan[CHANNELS];

static struct {
    char device[32];
    int gain; /* 1/65536; 65536 where the DAC applies the volume */
    int ok;   /* a device was given */
    void *pcm;
    int dac; /* /dev/shanling_dac on the jack, -1 */
    pthread_t thread;
    int running;
    int stop, opened;
    volatile int *mono_on, *swap_on;
} snd = { .dac = -1 };

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static PcmStream music_stream; /* only accessed with the mixer lock held */

/* hciplayer's Bluetooth soft volume for Q2 Pod's v (0-100), as q2video's bt_gain:
 * 0.002 v under 50, then 0.1 + 0.018 (v - 50), 1 at 100. "hNN", or none, is unity. */
static int gain_for(const char *volume) {
    if (!volume || volume[0] == 'h') return 65536;
    int v = atoi(volume);
    v = v < 0 ? 0 : v > 100 ? 100 : v;
    return 65536 * (v < 50 ? 2 * v : 18 * v - 800) / 1000;
}

/* The mix of every playing channel, n stereo frames. Called with the lock held. */
static void mix(int16_t *out, unsigned frames) {
    static int acc[2 * CHUNK];
    memset(acc, 0, sizeof acc);
    for (int c = 0; c < CHANNELS; ++c) {
        int streaming=c==CHANNELS-1&&music_stream.file!=0;
        if (!chan[c].data&&!streaming) continue;
        const uint8_t *d = chan[c].data;
        uint64_t pos = chan[c].pos;
        unsigned step = chan[c].step, len = chan[c].len;
        int l = chan[c].left, r = chan[c].right;
        for (unsigned f = 0; f < frames; ++f) {
            if (pos >> 16 >= len) {
                if (!chan[c].loop) {
                    chan[c].data = 0;
                    if(streaming)pcm_stream_close(&music_stream);
                    break;
                }
                pos %= (uint64_t)len << 16;
            }
            int sl,sr;
            if(streaming){if(!pcm_stream_frame(&music_stream,(unsigned)(pos>>16),&sl,&sr)){pcm_stream_close(&music_stream);break;}}
            else pcm_frame(d,chan[c].channels,(unsigned)(pos>>16),&sl,&sr);
            acc[2 * f] += sl * l;
            acc[2 * f + 1] += sr * r;
            pos += step;
        }
        chan[c].pos = pos;
    }
    for (unsigned i = 0; i < 2 * frames; ++i) {
        int v = acc[i] >> 9; /* Keep existing half-scale headroom for overlapping cues. */
        out[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
    }
}

/* /tmp/q2mono and /tmp/q2swap: Q2 Pod's ints, mapped once they exist */
static volatile int *map_flag(volatile int *have, const char *path) {
    if (have) return have;
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return 0;
    void *p = mmap(0, sizeof(int), PROT_READ, MAP_SHARED, fd, 0);
    close(fd);
    return p == MAP_FAILED ? 0 : p;
}

/* "usb": the card /proc/asound/cards lists as USB-Audio, as plughw:N,0 */
static int usb_device(char *out, unsigned size) {
    char b[4096];unsigned card;
    int fd=open("/proc/asound/cards",O_RDONLY|O_CLOEXEC);
    if(fd<0)return 0;
    int n=(int)read(fd,b,sizeof b-1);close(fd);
    if(n<=0||n>=(int)sizeof b-1)return 0;
    b[n]=0;
    if(!audio_usb_card(b,&card))return 0;
    int z=snprintf(out,size,"plughw:%u,0",card);
    return z>0&&(unsigned)z<size;
}

static int sound_open(void) {
    char dev[32];
    int err = 0, off = 0;
    if (!strcmp(snd.device, "usb")) {
        if(!usb_device(dev,sizeof dev)){logf_("Sound: no unique USB-Audio card; returning ownership");return 0;}
    }else snprintf(dev, sizeof dev, "%s", snd.device);
    int jack = !strcmp(dev, "plughw:0,0");
    for (int i = 0; i < (jack ? 20 : 50) && !__atomic_load_n(&snd.stop,__ATOMIC_RELAXED) && (err = snd_pcm_open(&snd.pcm, dev, 0, 0)); ++i)
        snd.pcm = 0, usleep(100000);
    if (!snd.pcm) {
        fprintf(stderr, "Sound: can't open %s: %s\n", dev, snd_strerror(err));
        return 0;
    }
    if(__atomic_load_n(&snd.stop,__ATOMIC_RELAXED))return 0;
    /* S16_LE, RW_INTERLEAVED, stereo, resampled as needed; bluealsa claims its PCM here */
    for (int i = 0; (err = snd_pcm_set_params(snd.pcm, 2, 3, 2, RATE, 1, jack ? LATENCY_JACK : LATENCY_OTHER)) == -EBUSY &&
                    !jack && i < 50 && !__atomic_load_n(&snd.stop,__ATOMIC_RELAXED);
         ++i)
        usleep(100000);
    if (err) {
        fprintf(stderr, "Sound: %s: %s\n", dev, snd_strerror(err));
        snd_pcm_close(snd.pcm);
        snd.pcm = 0;
        return 0;
    }
    if(__atomic_load_n(&snd.stop,__ATOMIC_RELAXED))return 0;
    if (jack && (snd.dac = open(DAC, O_RDWR | O_CLOEXEC)) >= 0)
        ioctl(snd.dac, DAC_PCM, &off), ioctl(snd.dac, DAC_MUTE, &off);
    printf("Sound: %s at %d Hz\n", dev, RATE);
    return 1;
}

/* All potentially blocking ALSA teardown stays on the mixer thread.
 * A successful join is proof that PCM and DAC ownership have been released. */
static void sound_close(void){
    if(snd.pcm){snd_pcm_drop(snd.pcm);snd_pcm_close(snd.pcm);snd.pcm=0;}
    int on=1;
    if(snd.dac>=0){ioctl(snd.dac,DAC_MUTE,&on);close(snd.dac);snd.dac=-1;}
}
static void *mixer(void *unused) {
    (void)unused;
    int16_t buf[2 * CHUNK];
    if (!sound_open()) {__atomic_store_n(&snd.opened,-1,__ATOMIC_RELAXED);sound_close();return 0;}
    __atomic_store_n(&snd.opened,1,__ATOMIC_RELAXED);
    unsigned consecutive_errors=0;
    for (unsigned n = 0; !__atomic_load_n(&snd.stop,__ATOMIC_RELAXED); ++n) {
        if (!(n % 200)) snd.mono_on = map_flag(snd.mono_on, MONO_FILE), snd.swap_on = map_flag(snd.swap_on, SWAP_FILE);
        pthread_mutex_lock(&lock);
        mix(buf, CHUNK);
        pthread_mutex_unlock(&lock);
        int gain = __atomic_load_n(&snd.gain,__ATOMIC_RELAXED), mono = snd.mono_on && *snd.mono_on, swap = snd.swap_on && *snd.swap_on;
        for (unsigned i = 0; i < 2 * CHUNK; i += 2) {
            int l = buf[i] * gain >> 16, r = buf[i + 1] * gain >> 16;
            if (mono) l = r = (l + r) >> 1;
            buf[i] = (int16_t)(swap ? r : l), buf[i + 1] = (int16_t)(swap ? l : r);
        }
        unsigned written=0;
        while(written<CHUNK&&!__atomic_load_n(&snd.stop,__ATOMIC_RELAXED)){
            long w=snd_pcm_writei(snd.pcm,buf+2*written,CHUNK-written);
            if(w>0&&(unsigned long)w<=CHUNK-written){written+=(unsigned)w;consecutive_errors=0;}
            else{
                if(w<0&&!__atomic_load_n(&snd.stop,__ATOMIC_RELAXED))snd_pcm_recover(snd.pcm,(int)w,1);
                if(++consecutive_errors>=50){
                    logf_("Audio output unavailable; returning ownership");
                    __atomic_store_n(&snd.opened,-1,__ATOMIC_RELAXED);
                    goto done;
                }
                usleep(20000);
            }
        }
    }
done:
    sound_close();
    return 0;
}

void snd_start(const char *device, const char *volume) {
    if(snd.running)return;
    __atomic_store_n(&snd.opened,0,__ATOMIC_RELAXED);
    snd.ok = device && device[0] && strcmp(device, "-");
    if (!snd.ok) {
        printf("Sound: none (no output given)\n");
        return;
    }
    snprintf(snd.device, sizeof snd.device, "%s", device);
    snd.gain = gain_for(volume);
    __atomic_store_n(&snd.stop,0,__ATOMIC_RELAXED);
    snd.running = !pthread_create(&snd.thread, 0, mixer, 0);
}

void snd_system_volume(const char *arg){__atomic_store_n(&snd.gain,gain_for(arg),__ATOMIC_RELAXED);}
int snd_on(void) { return snd.running; }
int snd_status(void){return snd.running?__atomic_load_n(&snd.opened,__ATOMIC_RELAXED):-1;}
int snd_active(int c) {
 if(c<0||c>=CHANNELS)return 0;
 pthread_mutex_lock(&lock);int active=chan[c].data!=0||(c==CHANNELS-1&&music_stream.file!=0);pthread_mutex_unlock(&lock);return active;
}

int snd_shutdown(void) {
    if (!snd.running) return 1;
    __atomic_store_n(&snd.stop,1,__ATOMIC_RELAXED);
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    t.tv_nsec+=20000000L;
    if(t.tv_nsec>=1000000000L){t.tv_nsec-=1000000000L;t.tv_sec++;}
    /* Never give firmware ownership while the mixer is still in ALSA.
     * The route polls again; on process exit firmware's waitpid restores audio. */
    if (pthread_timedjoin_np(snd.thread, 0, &t)) return 0;
    snd.running = 0;
    snd_stop_all();
    __atomic_store_n(&snd.opened,0,__ATOMIC_RELAXED);
    return 1;
}

static void levels(int c, int vol, int pan) {
    vol = clampi(vol, 0, 256);
    pan = clampi(pan, -256, 256);
    chan[c].left = vol * (pan > 0 ? 256 - pan : 256) >> 8;
    chan[c].right = vol * (pan < 0 ? 256 + pan : 256) >> 8;
}

int snd_play(const Sound *s, int vol, int pan, int loop) {
    if (snd_status()!=1 || __atomic_load_n(&snd.stop,__ATOMIC_RELAXED) || !s || !s->data || !s->len || s->channels>2 || !s->rate || vol <= 0) return -1;
    pthread_mutex_lock(&lock);
    /* a free channel, else the one nearest its end that isn't looping */
    int pick = -1;
    unsigned best = 0xffffffffu;
    for (int c = 0; c < CHANNELS-1; ++c) {
        if (!chan[c].data) {
            pick = c;
            break;
        }
        if (chan[c].loop) continue;
        unsigned left = chan[c].pos >> 16 >= chan[c].len ? 0 : chan[c].len - (unsigned)(chan[c].pos >> 16);
        if (left < best) best = left, pick = c;
    }
    if (pick >= 0) {
        chan[pick].data = s->data;
        chan[pick].len = s->len;
        chan[pick].channels = s->channels;
        chan[pick].pos = 0;
        chan[pick].step = (unsigned)(((uint64_t)s->rate << 16) / RATE);
        chan[pick].loop = loop;
        levels(pick, vol, pan);
    }
    pthread_mutex_unlock(&lock);
    return pick;
}

void snd_set(int c, int vol, int pan) {
    if (c < 0 || c >= CHANNELS) return;
    pthread_mutex_lock(&lock);
    levels(c, vol, pan);
    pthread_mutex_unlock(&lock);
}

void snd_stop(int c) {
    if (c < 0 || c >= CHANNELS) return;
    pthread_mutex_lock(&lock);
    chan[c].data = 0;
    if(c==CHANNELS-1)pcm_stream_close(&music_stream);
    pthread_mutex_unlock(&lock);
}

void snd_stop_all(void) {
    pthread_mutex_lock(&lock);
    for (int c = 0; c < CHANNELS; ++c) chan[c].data = 0;
    pcm_stream_close(&music_stream);
    pthread_mutex_unlock(&lock);
}

int snd_music(const Sound *s,int vol){
 if(snd_status()!=1||__atomic_load_n(&snd.stop,__ATOMIC_RELAXED)||!s||!s->data||!s->len||s->channels>2||!s->rate||vol<=0)return -1;
 int c=CHANNELS-1;pthread_mutex_lock(&lock);
 pcm_stream_close(&music_stream);
 chan[c].data=s->data;chan[c].len=s->len;chan[c].channels=s->channels;chan[c].pos=0;
 chan[c].step=(unsigned)(((uint64_t)s->rate<<16)/RATE);chan[c].loop=0;levels(c,vol,0);
 pthread_mutex_unlock(&lock);return c;
}

int snd_music_file(const char *path,int vol,unsigned rate,unsigned channels){
 if(snd_status()!=1||__atomic_load_n(&snd.stop,__ATOMIC_RELAXED)||vol<=0)return -1;
 int c=CHANNELS-1;pthread_mutex_lock(&lock);
 chan[c].data=0;
 if(!pcm_stream_open(&music_stream,path,rate,channels)){pthread_mutex_unlock(&lock);return -1;}
 chan[c].len=music_stream.frames;chan[c].channels=channels;chan[c].pos=0;
 chan[c].step=(unsigned)(((uint64_t)rate<<16)/RATE);chan[c].loop=0;levels(c,vol,0);
 pthread_mutex_unlock(&lock);return c;
}
