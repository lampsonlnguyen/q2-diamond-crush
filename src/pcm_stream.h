#ifndef DC_PCM_STREAM_H
#define DC_PCM_STREAM_H
#include <stdio.h>
#include <stdint.h>
enum { PCM_STREAM_BYTES=32768, PCM_STREAM_MAX=64*1024*1024 };
typedef struct {
 FILE *file;
 unsigned frames,rate,channels,first,count;
 uint8_t buffer[PCM_STREAM_BYTES];
} PcmStream;
/* Caller owns the stream; open/close/read must be serialized. */
int pcm_stream_open(PcmStream *,const char *,unsigned,unsigned);
void pcm_stream_close(PcmStream *);
int pcm_stream_frame(PcmStream *,unsigned,int *,int *);
#endif
