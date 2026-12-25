/* wide_view.h  --  how much more than the original's 320x240 pixels is shown. */
#ifndef WIDE_VIEW_H
#define WIDE_VIEW_H
#include "view.h"
#ifdef __cplusplus
extern "C" {
#endif

/* The settings: a wide window shows more; and window pixels to one of the game's, 0 = 240 high. */
extern int g_wide, g_zoom;
int port_view_wide(void), port_view_zoom(void);     /* the same, but 0 in classic mode */

void port_view_update(void);        /* once before each frame of the game      */
/* What the window has room for. The level's size in pixels, or 0 where it has no
 * edge: the zoom stops where the level would no longer fill the window. */
void port_gpu_view_margin(int levelW, int levelH, int *x, int *y);
/* The game has run out of texture memory (0) or main memory (1). */
void port_view_full(int kind);

/* Where a sound at x (0 to 320 is the original's picture) is heard from. */
int port_view_pan(int x);

/* Texture memory below the original's (more_vram.c), only for a wider view.
 * Places are in VRAM pixels; the free functions return 0 for the original's. */
void port_more_reset(void);
int port_more_take(short *x, short *y, int w, int h, int depth);
int port_more_free(int x, int y);
int port_more_take_palette(short *x, short *y, int deep);
int port_more_free_palette(int x, int y);
int port_more_has_room(int original, int unitsLeft);
void port_more_used(int *now, int *most, int *all);

#ifdef __cplusplus
}
#endif
#endif
