#include "pad_input.h"
#include "ps.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
static int parse(const char *s,PadReport *r){return pad_parse(s,strlen(s),r);}
static int event(PadState *s,const char *m,PadEvent *e){PadReport r;assert(parse(m,&r));return pad_event(s,&r,e);}
static void send_report(int fd,const struct sockaddr_un *a,const char *s){
 assert(sendto(fd,s,strlen(s),0,(const struct sockaddr *)a,sizeof *a)==(ssize_t)strlen(s));
}
int main(void){
 PadReport r;PadEvent e;PadState state={0};
 assert(parse("p 7fff -32768 32767 0 0 1023 0\n",&r)&&r.lx==-32768&&r.ly==32767);
 const char *bad[]={"p 8000 0 0 0 0 0 0","p 1 32768 0 0 0 0 0","p 1 -32769 0 0 0 0 0","p 1 0 0 0 0 -1 0","p 1 0 0 0 0 1024 0","p 1 0 0 0 0 0","p 1 0 0 0 0 0 0 extra","p ffffffffffffffffffff 0 0 0 0 0 0","p 1-1 0 0 0 0 0","p +1 0 0 0 0 0 0"};
 for(unsigned i=0;i<sizeof bad/sizeof *bad;i++)assert(!parse(bad[i],&r));
 assert(!pad_parse("p 0 0 0 0 0 0 0\0",16,&r));
 assert(event(&state,"p 1 0 0 0 0 0 0",&e)&&e.kind=='k'&&e.b==K_CENTRE);
 assert(!event(&state,"p 1 0 0 0 0 0 0",&e));
 assert(event(&state,"p 801 0 0 0 0 0 0",&e)&&e.kind=='p'&&e.a==0&&e.b==-1);
 assert(!event(&state,"p 0 0 0 0 0 0 0",&e));
 assert(event(&state,"p 0 18000 0 0 0 0 0",&e)&&e.a==1&&e.b==0);
 assert(!event(&state,"p 0 11000 0 0 0 0 0",&e));
 assert(!event(&state,"p 0 9000 0 0 0 0 0",&e));
 assert(!event(&state,"p 0 15000 0 0 0 0 0",&e));
 assert(event(&state,"p 0 -17000 0 0 0 0 0",&e)&&e.a==-1);
 assert(event(&state,"p 1000 0 0 0 0 0 0",&e)&&e.b==1);
 assert(!event(&state,"p 0 0 0 0 0 0 0",&e));
 assert(!event(&state,"p 100 0 0 0 0 0 0",&e)); /* Xbox handled by firmware */
 assert(event(&state,"p 2 0 0 0 0 0 0",&e)&&e.b==K_RETURN);
 assert(!event(&state,"p 2 0 0 0 0 0 0",&e));
 char dir[]="/tmp/dc-pad-XXXXXX";assert(mkdtemp(dir));
 char path[100];snprintf(path,sizeof path,"%s/pad",dir);
 int fd=pad_socket_open(path);assert(fd>=0);
 assert(pad_socket_open(path)<0); /* do not steal live listener */
 int sender=socket(AF_UNIX,SOCK_DGRAM,0);assert(sender>=0);
 struct sockaddr_un a={0};a.sun_family=AF_UNIX;strcpy(a.sun_path,path);
 state=(PadState){0};
 send_report(sender,&a,"malformed");
 send_report(sender,&a,"p 2000 0 0 0 0 0 0\n");
 assert(pad_socket_event(fd,&state,&e)&&e.a==-1);
 assert(!pad_socket_event(fd,&state,&e));
 send_report(sender,&a,"p 0 0 0 0 0 0 0\n");
 send_report(sender,&a,"p 1 0 0 0 0 0 0\n");
 assert(pad_socket_event(fd,&state,&e)&&e.b==K_CENTRE);
 pad_socket_close(fd,path);assert(access(path,F_OK)!=0);close(sender);assert(!rmdir(dir));
 puts("Devices controller parser, edge mapping, stick dead zone and datagram socket passed");
 return 0;
}
