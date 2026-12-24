/* =============================================================================
 * smooth.h  --  pictures between two steps of the game
 * =============================================================================
 * The game goes on at its own 50 steps a second. A screen that shows more gets
 * pictures in between: the packets of the last step are drawn again, moved back
 * towards where the same things were one step earlier. Nothing here writes to
 * the game's memory, so a run gives the same result with it on or off.
 *
 * What is matched from step to step is a Drawable (see src/cxx/drawable.hh) and,
 * for polygons, the how-manieth packet it queued. port/cxx/patches.py puts the
 * calls for the game's side into src/cxx.
 * ========================================================================== */
#ifndef PORT_SMOOTH_H
#define PORT_SMOOTH_H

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
void port_smooth_tag(void *packet); /* from this one, although queued later     */
void port_smooth_forget(void *drawable); /* a new one: it may have the address of an old one */

/* ---- the renderer's side ------------------------------------------------- */
typedef struct SmoothMove {
    float x, y;                     /* the whole packet                         */
    int   points;                   /* a polygon that changes shape: how many   */
    float px[4], py[4];             /* ... and each point, instead of x and y   */
} SmoothMove;

void port_smooth_note(void *packet);     /* it was queued                       */
void port_smooth_ready(void);            /* the list is complete                */
int  port_smooth_usable(void);           /* 0 = nothing to draw in between      */
/* Where to draw it when `back` (1 to 0) of the last step is still to come. 0 if
 * it was not queued by itself: a tile, which goes with the rest of its layer. */
int  port_smooth_move(void *packet, float back, SmoothMove *out);

#ifdef __cplusplus
}
#endif

#endif /* PORT_SMOOTH_H */
