#include "memory_stats.h"
#include "ps.h"
#include <string.h>
static int field(const char *line,const char *key,long *out){
 size_t len=strlen(key);
 if(strncmp(line,key,len))return 0;
 long v;char unit[8];
 if(sscanf(line+len,"%ld %7s",&v,unit)!=2||v<0||strcmp(unit,"kB"))return 0;
 *out=v;return 1;
}
int memory_stats_read(FILE *f,MemoryStats *s){
 *s=(MemoryStats){-1,-1,-1};
 if(!f)return 0;
 char line[160];
 while(fgets(line,sizeof line,f)){
  if(field(line,"VmRSS:",&s->rss))continue;
  if(field(line,"VmHWM:",&s->peak))continue;
  field(line,"VmSize:",&s->virtual_kb);
 }
 return s->rss>=0||s->peak>=0||s->virtual_kb>=0;
}
void memory_log(const char *phase){
 FILE *f=fopen("/proc/self/status","r");MemoryStats s;
 int ok=memory_stats_read(f,&s);if(f)fclose(f);
 if(ok)logf_("Memory [%s]: RSS=%ld KiB peak=%ld KiB virtual=%ld KiB",phase,s.rss,s.peak,s.virtual_kb);
 else logf_("Memory [%s]: /proc/self/status unavailable",phase);
}
