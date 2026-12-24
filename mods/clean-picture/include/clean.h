/* =============================================================================
 * clean.h  --  the same picture, drawn cleaner
 * =============================================================================
 * Walls: the strips of polygons between two outlines (Rope and Ribbon in
 * src/cxx/effects.cc). Shadows: under those who walk. Nothing here changes how
 * the game goes on.
 * ========================================================================== */
#ifndef CLEAN_H
#define CLEAN_H

#ifdef __cplusplus
extern "C" {
#endif

int  clean_walls(void);
int  clean_shadows(void);
int  clean_tints(void);

/* ---- the game's side: ../patches.py ------------------------------------- */
void clean_wall_place(void *strip, int parallax, int backParallax);
/* Piece i of a strip is ready to be queued: its light, and how far away it is. */
void clean_wall_piece(void *strip, void *packet, int i, int count, int lit, int backFar);
void clean_shadows_place(void *world);  /* everything has its place on the screen */
void clean_tint_player(void *player);   /* he has the colour of the last zone he touched */

/* ---- the renderer's side ------------------------------------------------- */
float clean_quad_depth(void *packet);

#ifdef __cplusplus
}
#endif
#endif
