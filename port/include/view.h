/* =============================================================================
 * view.h  --  a picture wider than the original's 320 pixels
 * =============================================================================
 * The game still works with 320 pixels: menus, counters, bosses and effects
 * keep their places, and the camera's x is still the left edge of those 320.
 * The port shows g_viewMargin more pixels on each side of them. So a position
 * on the screen runs from -g_viewMargin to 320 + g_viewMargin.
 *
 * The margin is 0 for the original picture, and then nothing differs from it.
 * Zoomed out (the zoom setting) there is also more above and below the 240 lines:
 * g_viewMarginY on each side, and y runs from -g_viewMarginY to 240 + g_viewMarginY.
 *
 * Both stay 0 unless something sets them before a frame (mods/wide-view does).
 * ========================================================================== */
#ifndef PORT_VIEW_H
#define PORT_VIEW_H

#ifdef __cplusplus
extern "C" {
#endif

#define VIEW_W      320             /* the original's */
#define VIEW_H      240
#define VIEW_MARGIN 272             /* the most: a little over 32:9 */
#define VIEW_ZOOM_X 800             /* the most when zoomed out: 1920x1080 */
#define VIEW_ZOOM_Y 420

extern int g_viewMargin, g_viewMarginY;
/* How far the camera stays from the sides of the level: as g_viewMargin, but 0 in
 * a level of one screen's width, which goes on beside itself as mirror images. */
extern int g_viewEdge;
/* The same three for everything that decides: when something begins, how far the camera goes. They are
 * those above, but in a replay those of the recording (g_viewKept), and then no more than that is drawn. */
/* Where the picture is in the window, black bars left out; 0 = there is no window. */
int port_gpu_view(int *x, int *y, int *w, int *h);
extern int g_playMargin, g_playMarginY, g_playEdge, g_viewKept;
/* Pixels around the picture that a layer is made for too, as it may be drawn again further on. */
extern int g_viewAround;
/* There is no player to follow: something else moves the camera, within the level. */
extern int g_viewFree;
/* How far back the player wants the camera, in steps from 0 = as the original; may be 0. */
extern int (*g_viewFar)(void);

/* A sprite packet that copies from the picture: from where, counted from the top
 * left corner that is shown. The packet itself has no room for that much. */
void port_gpu_note_source(void *packet, int x, int y);
/* Room for a packet of this frame, when the game's own has run out. Never 0. */
void *port_view_packet(unsigned bytes);
int  port_view_forced(void);        /* PORT_VIEW=<width>, for tests; else 0    */

/* A tile layer was made: which map columns it has, the size it repeats at in
 * tiles, and how fast it moves with the camera (0x10000 = like the level) and by itself. */
void port_view_note_layer(void *grid, int firstColumn, int columns, int w, int h,
                          int wrapX, int wrapY, int scrollX, int speedX, int levelWidth);
/* The same for the rows, after it. */
void port_view_note_rows(void *grid, int firstRow, int rows, int wrapY, int scrollY, int speedY, int levelHeight);

/* Drawn just before a layer's packets: the renderer draws everything between
 * the next two draw offsets again and again, stepX and stepY pixels apart, as
 * far as the picture goes. 0 = not in that direction. With mirror, every other
 * copy in that direction is reversed. */
#define REPEAT_MIRROR_X 1
#define REPEAT_MIRROR_Y 2
void SetRepeat(void *packet, int stepX, int stepY, int mirror);
/* Makes the layer of that packet bigger, and moves it. The steps grow with it. */
void SetRepeatSize(void *packet, float size, float moveX, float moveY);
/* How far on a layer looks the same again, in pixels; 0 = never, or no layer. */
void port_view_layer_size(void *grid, int *stepX, int *stepY);
/* Nothing of a layer is in the picture. Its place in the map is in tiles; one that repeats is never out. */
int  port_view_layer_out(void *grid, int firstX, int columns, int firstY, int rows, int wrapX, int wrapY);
void port_view_repeat(void *grid);  /* adds that packet if the layer needs it  */
int  port_view_wide_grid(void *grid); /* draws a BigGrid; 0 = use its own way  */

#define REPEAT_PACKET_SIZE 24

#ifdef __cplusplus
}
#endif

#endif /* PORT_VIEW_H */
