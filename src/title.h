#ifndef DIAMOND_TITLE_H
#define DIAMOND_TITLE_H
#include <stdint.h>
enum { TITLE_W=375,TITLE_H=320,TITLE_GW=59,TITLE_GH=69,TITLE_HW=258,TITLE_HH=58 };
int title_load(const char *path);
void title_unload(void);
void title_frame(uint32_t *dst,unsigned frame);
void title_header(uint32_t *dst);
#endif
