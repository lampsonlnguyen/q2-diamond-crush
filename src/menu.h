#ifndef DIAMOND_MENU_H
#define DIAMOND_MENU_H
#include <stdint.h>
enum { MENU_CENTER=187, MENU_FIRST_Y=66, MENU_LAST_Y=284, MENU_STEP=26, MENU_ROW_H=24, MENU_LEFT=30, MENU_WIDTH=315, MENU_MAX_ROWS=8 };
typedef enum { NOTICE_NO_IPG, NOTICE_WRONG_IPG, NOTICE_NO_GEMS, NOTICE_COUNT } ResourceNotice;
void menu_resource_notice(uint32_t *dst,ResourceNotice notice);
int menu_row_y(unsigned count,unsigned row);
int menu_hit(unsigned count,int x,int y);
/* Bounded menu navigation; separate from board wheel travel. */
int menu_move(int row,unsigned count,int direction);
int wheel_config_load(const char *path);
int wheel_steps(int delta,int *remainder);
int menu_wheel(int row,unsigned count,int delta,int *remainder);
int menu_text_width(const char *s,int uppercase);
int menu_art_load(const char *path);
int menu_art(uint32_t *dst);
void menu_capture_logo(const uint32_t *src);
void menu_background(uint32_t *dst,const uint32_t *scene);
void menu_text(uint32_t *dst,const char *s,int cx,int y,uint32_t color);
void menu_button(uint32_t *dst,const char *s,unsigned count,unsigned row,int selected,int enabled);
#endif
