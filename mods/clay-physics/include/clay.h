/* =============================================================================
 * clay.h  --  clayballs are things in the world, not just points
 * =============================================================================
 * An option (clay_physics = 1, F4, or PORT_CLAY=1 in tests). The code is in
 * game/clay.cc; patches.py puts these calls into src/cxx. When it is off they
 * change nothing.
 * ========================================================================== */
#ifndef CLAY_H
#define CLAY_H
#ifdef __cplusplus
extern "C" {
#endif

int  clay_wanted(void);             /* the setting                               */
int  clay_colours(void);            /* the setting                               */
int  clay_start(void);              /* for tests, PORT_CLAY=n: so many from the start, if more than 1 */
int  clay_on(void);                 /* and not a recorded demo                   */

/* The stock. orbs is the game's own counter, which cannot count this far. */
int  clay_count(int orbs);          /* for the display: orbs when it is off      */
int  clay_add(int n);               /* 1 = done                                  */

/* Throwing. p is the Player. */
int  clay_ready(void);              /* the next shot is a clayball               */
int  clay_again(void *p);           /* shoot is still held                       */
void clay_frame(void);              /* at the start of each step                 */
void clay_place(void);              /* when the camera is where it will be */
int  clay_throw(void *p);           /* 1 = done                                  */
void *clay_make(void *spawn, int burst);    /* a ball instead of a ClayPickup; 0 = none */
void clay_forget(void *def);        /* the level is put back after a death       */
void *clay_sprite(unsigned id, void *file); /* the sprite file that is used for id      */

int  clay_draw(void *context);      /* a SpriteContext; 1 = it was a ball, and is drawn */
int  clay_margin_x(void);           /* how much more than the game's picture is to be seen */
int  clay_margin_y(void);

/* The third digit. */
enum { CLAY_HUD_NEW, CLAY_HUD_ADD, CLAY_HUD_TICK, CLAY_HUD_WAKE, CLAY_HUD_SET, CLAY_HUD_COUNT,
       CLAY_HUD_HIDE, CLAY_HUD_HOLD, CLAY_HUD_RELEASE, CLAY_HUD_DELETE };
void clay_hud(int what);
void clay_digit(void *digit);       /* every digit, once a frame                 */

#ifdef __cplusplus
}
#endif
#endif
