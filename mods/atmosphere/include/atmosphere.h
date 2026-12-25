/* =============================================================================
 * atmosphere.h  --  FREE FALL: a map so high that its top is in space
 * =============================================================================
 * It is level 30, see own_stage.h. What there is at which height, in pixels from the top;
 * the map and what happens on the way both go by this.
 * ========================================================================== */
#ifndef ATMOSPHERE_H
#define ATMOSPHERE_H
#include "own_stage.h"
#ifdef __cplusplus
extern "C" {
#endif

enum { FALL_LEVEL = 30, FALL_WIDTH = 90, FALL_HEIGHT = 480 };
enum {
    AIR_BEGINS = 2500,                      /* above it nothing holds him, and one hears little */
    AIR_BURNS  = 3300,                      /* he glows most                                    */
    AIR_THICK  = 4200,                      /* no more glow, and all sounds                     */
    CLOUDS     = 4700,                      /* the middle of them                               */
    AIR_CALM   = 6200                       /* from here on it is a level like any other        */
};

/* How it is just now, for the sound. */
typedef struct Fall { int steps; float space, wind, heat; } Fall;
extern volatile Fall g_fall;

/* ---- game/atmosphere.cc ---- */
void fall_begun(void);
int  fall_speed(int speed, int y);          /* how fast he falls, once gravity had its say */

#ifdef __cplusplus
}
#endif
#endif
