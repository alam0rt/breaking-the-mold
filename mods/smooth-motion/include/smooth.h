/* =============================================================================
 * smooth.h  --  pictures between two steps of the game
 * =============================================================================
 * The game goes on at its own 50 steps a second. A screen that shows more gets
 * pictures in between: the packets of the last step are drawn again, moved back
 * towards where the same things were one step earlier. Nothing here writes to
 * the game's memory, so a run gives the same result with it on or off.
 *
 * What is matched from step to step is a Drawable (see src/cxx/drawable.hh) and,
 * for polygons, the how-manieth packet it queued. ../patches.py puts the
 * calls for the game's side into src/cxx.
 * ========================================================================== */
#ifndef PORT_SMOOTH_H
#define PORT_SMOOTH_H

#include "port_hooks.h"

#ifdef __cplusplus
extern "C" {
#endif

int  port_smooth_on(void);          /* wanted, and there is a use for it        */
int  port_smooth_forced(void);      /* PORT_SMOOTH=n: n pictures a step, for tests; else 0 */

/* ---- the game's side ----------------------------------------------------- */
void port_smooth_begin(void);       /* the drawing list is about to be drawn    */
void port_smooth_owner(void *drawable);  /* the next packets are from this one; 0 = no more */
/* Where the thing itself is on the screen. Without this the corner of its
 * picture counts, and that jumps about when an animation changes the picture. */
void port_smooth_anchor(void *drawable, int x, int y);
/* What decides the place of a layer, across or down. The camera goes from `first` to `last`. */
typedef struct LayerWay { int cam, first, last, scroll, fromEnd, drift, speed; } LayerWay;
/* It is about to be put at whole pixels. `before` = its drift counts as it is now, and
 * not after the next bit of it. */
void port_smooth_layer(void *drawable, const LayerWay *x, const LayerWay *y, int before);
int  port_smooth_layers(void);      /* wanted: layers by less than a pixel      */
void port_smooth_tag(void *packet); /* from this one, although queued later     */
void port_smooth_forget(void *drawable); /* a new one: it may have the address of an old one */

/* Klaymen on foot, and how many pixels he can go before a wall or the floor. 0 = not there. */
enum { SMOOTH_FAR = 40 };
typedef struct PlayerRoom {
    void *drawable;
    int   x, y, cameraX, cameraY;
    int   left, right, down;
} PlayerRoom;
int  port_smooth_player(PlayerRoom *out);

/* ---- the renderer's side ------------------------------------------------- */
void port_smooth_note(void *packet);     /* it was queued                       */
void port_smooth_ready(void);            /* the list is complete                */
int  port_smooth_ahead(void);            /* moved on from the last step, instead of towards it */
int  port_smooth_usable(void);           /* 0 = nothing to draw in between      */
/* Where to draw it when `back` (1 to 0) of the last step is still to come. 0 if
 * it was not queued by itself: a tile, which goes with the rest of its layer.
 * back < 0: the picture of the step itself. */
int  port_smooth_move(void *packet, float back, PacketMove *out);

#ifdef __cplusplus
}
#endif

#endif /* PORT_SMOOTH_H */
