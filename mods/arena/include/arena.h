/* =============================================================================
 * arena.h  --  the Space Arena: a map that is not on the disc
 * =============================================================================
 * pc/arena_stage.c makes it when it is first needed, out of the player's own disc:
 * stones and statues of Skullmonkey Gate, the lava lamp of the 1970's, and a sky that is
 * worked out here. It is level 31, see own_stage.h.
 * ========================================================================== */
#ifndef ARENA_H
#define ARENA_H
#include "own_stage.h"
#ifdef __cplusplus
extern "C" {
#endif

enum { ARENA_LEVEL = 31, ARENA_LAMPS = 3 };

/* A lamp: where its glass begins, in pixels at its own depth, and how the wax shines. */
typedef struct ArenaLamp {
    int x, y, scroll, z;                    /* scroll: 16.16, share of the camera */
    unsigned char r, g, b;
} ArenaLamp;
extern ArenaLamp g_arenaLamps[ARENA_LAMPS];
/* The wax: the tiles to draw it into, 16x16 with 4 bits a pixel. */
int  arena_wax_count(int lamp);
const unsigned char *arena_wax(int lamp, int i, int *tile);     /* as it is now */
void arena_wax_step(int lamp);              /* moves it on, and draws it */

/* ---- game/arena.cc ---------------------------------------------------------- */
void arena_begun(void);
int  arena_fall(int speed);                 /* how fast he falls, once gravity had its say */

#ifdef __cplusplus
}
#endif
#endif
