#ifndef DC_PAD_INPUT_H
#define DC_PAD_INPUT_H
#include <stddef.h>
#define DC_PAD_PATH "/tmp/q2-devices.pad"
enum { PAD_A=1,PAD_B=2,PAD_VIEW=0x40,PAD_MENU=0x80,PAD_XBOX=0x100,
 PAD_UP=0x800,PAD_DOWN=0x1000,PAD_LEFT=0x2000,PAD_RIGHT=0x4000 };
typedef struct { unsigned buttons; int lx,ly,rx,ry,lt,rt; } PadReport;
typedef struct { unsigned buttons; int direction; } PadState;
typedef struct { int kind,a,b,c; } PadEvent;
/* A complete snapshot, not a delta. Invalid input does not change state. */
int pad_parse(const char *,size_t,PadReport *);
int pad_event(PadState *,const PadReport *,PadEvent *);
/* Only remove a socket successfully bound by this process. */
int pad_socket_open(const char *path);
void pad_socket_close(int fd,const char *path);
int pad_socket_event(int fd,PadState *,PadEvent *);
#endif
