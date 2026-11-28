#ifndef DC_PANEL_H
#define DC_PANEL_H
#include <stdint.h>
/* Rotate the 375x320 XRGB landscape view into 320x375 portrait panel.
 * stride is in uint32_t pixels, and may include padding. */
void panel_rotate(uint32_t *dst,unsigned stride,const uint32_t *src);
/* Rectangles are half-open landscape coordinates. */
typedef struct { unsigned x0,y0,x1,y1; } PanelRect;
typedef struct { unsigned front; PanelRect pending[2]; } PanelPages;
int panel_rect_empty(PanelRect r);
PanelRect panel_rect_full(void);
void panel_rotate_region(uint32_t *,unsigned,const uint32_t *,PanelRect);
void panel_pages_reset(PanelPages *,unsigned front);
PanelRect panel_pages_prepare(PanelPages *,PanelRect changed);
void panel_pages_commit(PanelPages *);
#endif
