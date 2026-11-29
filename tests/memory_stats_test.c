#include "memory_stats.h"
#include <assert.h>
#include <stdio.h>
void logf_(const char *fmt,...){(void)fmt;}
int main(void){
 MemoryStats s;
 assert(!memory_stats_read(0,&s)&&s.rss==-1&&s.peak==-1&&s.virtual_kb==-1);
 FILE *f=tmpfile();assert(f);
 fputs("Name: test\nVmSize: 12000 kB\nVmHWM: 4200 kB\nVmRSS: 3900 kB\nVmRSSExtra: 999 kB\n",f);
 rewind(f);assert(memory_stats_read(f,&s)&&s.rss==3900&&s.peak==4200&&s.virtual_kb==12000);fclose(f);
 f=tmpfile();assert(f);fputs("VmRSS: -4 kB\nVmHWM: 20 MB\nVmSize: 0 kB\n",f);
 rewind(f);assert(memory_stats_read(f,&s)&&s.rss==-1&&s.peak==-1&&s.virtual_kb==0);fclose(f);
 return 0;
}
