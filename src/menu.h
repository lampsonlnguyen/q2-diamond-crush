#ifndef DIAMOND_MENU_H
#define DIAMOND_MENU_H
#include <stdint.h>
enum { MENU_TOP=91, MENU_STEP=27, MENU_LEFT=58, MENU_WIDTH=259 };
int menu_art_load(const char *path);
int menu_art(uint32_t *dst);
void menu_text(uint32_t *dst,const char *s,int cx,int y,uint32_t color);
void menu_button(uint32_t *dst,const char *s,int row,int selected,int enabled);
#endif
