/* =============================================================================
 * water.h  --  water with waves
 * =============================================================================
 * The game mirrors the picture in a few places: a TileSet whose mesh is upside
 * down, one flat piece of the picture (WarpedGrid in src/cxx/effects.cc). Here
 * that piece is a surface instead, with waves on it. game/water.cc puts it in
 * the game, pc/water_sim.c moves it.
 *
 * To make something act on the water, call water_push. It does not matter what
 * calls it; it does nothing where there is no water.
 * ========================================================================== */
#ifndef WATER_H
#define WATER_H
#ifdef __cplusplus
extern "C" {
#endif

int  water_wanted(void);                /* the settings                              */
int  smooth_bends(void);

/* ---- for everything that touches water: places in the level, in pixels ----- */
/* Where the water begins, or -1 if there is none in the picture. */
int  water_top(void);
/* Something at x, with its feet at y, that is so wide, pushes it down that hard:
 * 1 is a step, 4 a jump, 10 something big. */
void water_push(float x, float y, float width, float force);
/* How high it is there, in pixels, up is more. */
float water_height(float x, float y);

/* ---- the game's side -------------------------------------------------------- */
enum { WATER_SLUDGE, WATER_GOO, WATER_LAKE };       /* what it is like: water_sim.c */
void *water_grid(int z, void *mesh, int n);         /* instead of a WarpedGrid; 0 = it is no water */
void water_bodies(void);                            /* everything that stands near it pushes */

/* ---- the surface ------------------------------------------------------------- */
struct SurfaceTable;
/* It is in the picture in this step: at which line of the level, how high, and what part. */
void water_sim_place(int kind, int left, int top, int width, int height);
void water_sim_step(void);
struct SurfaceTable *water_sim_table(void);

#ifdef __cplusplus
}
#endif
#endif
