/* =============================================================================
 * view.h  --  a picture wider than the original's 320 pixels
 * =============================================================================
 * The game still works with 320 pixels: menus, counters, bosses and effects
 * keep their places, and the camera's x is still the left edge of those 320.
 * The port shows g_viewMargin more pixels on each side of them. So a position
 * on the screen runs from -g_viewMargin to 320 + g_viewMargin.
 *
 * The margin is 0 for the original picture, and then nothing differs from it.
 * It is worked out before every frame, from the window's shape and the level:
 * see port_view_update in port/cxx/extra/wide_view.cc.
 * ========================================================================== */
#ifndef PORT_VIEW_H
#define PORT_VIEW_H

#ifdef __cplusplus
extern "C" {
#endif

#define VIEW_W      320             /* the original's */
#define VIEW_H      240
#define VIEW_MARGIN 272             /* the most: a little over 32:9 */

extern int g_viewMargin;

void port_view_update(void);        /* once before each frame of the game      */
int  port_gpu_view_margin(void);    /* what the window has room for            */
int  port_view_forced(void);        /* PORT_VIEW=<width>, for tests; else 0    */

/* A tile layer was made: which map columns it has, the size it repeats at in
 * tiles, and how fast it moves with the camera (0x10000 = like the level) and by itself. */
void port_view_note_layer(void *grid, int firstColumn, int columns, int w, int h,
                          int wrapX, int wrapY, int scrollX, int speedX, int levelWidth);

/* Drawn just before a layer's packets: the renderer draws everything between
 * the next two draw offsets again and again, stepX and stepY pixels apart, as
 * far as the picture goes. 0 = not in that direction. With mirror, every other
 * copy sideways is reversed. */
void SetRepeat(void *packet, int stepX, int stepY, int mirror);
/* How far on a layer looks the same again, in pixels; 0 = never, or no layer. */
void port_view_layer_size(void *grid, int *stepX, int *stepY);
void port_view_repeat(void *grid);  /* adds that packet if the layer needs it  */
int  port_view_wide_grid(void *grid); /* draws a BigGrid; 0 = use its own way  */

#define REPEAT_PACKET_SIZE 16

#ifdef __cplusplus
}
#endif

#endif /* PORT_VIEW_H */
