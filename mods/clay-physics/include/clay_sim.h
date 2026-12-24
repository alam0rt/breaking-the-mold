/* =============================================================================
 * clay_sim.h  --  clay as a material
 * =============================================================================
 * Thousands of particles on a grid (MLS-MPM). It is elastic until it is pressed
 * or pulled too hard; then it stays as it is, so it can be squashed, smeared,
 * torn and stuck together. Pixels and frames; y goes down. pc/clay_sim.c.
 * ========================================================================== */
#ifndef CLAY_SIM_H
#define CLAY_SIM_H
#ifdef __cplusplus
extern "C" {
#endif

/* Something that moves and that clay cannot go through. */
typedef struct ClaySolid {
    float l, t, r, b, vx, vy;
    int   platform;                     /* 1 = only its top                         */
    float hit, hitX;                    /* out: how hard clay flew against it, and to where */
} ClaySolid;

void clay_sim_reset(int width, int height);
int  clay_sim_unit(float r);            /* of how many particles a ball is          */
void clay_sim_ball(float x, float y, float r, float vx, float vy, const unsigned char *colour, int wait);
void clay_sim_step(ClaySolid *solids, int count);
int  clay_sim_take(float l, float t, float r, float b);     /* how many particles were taken away */
float clay_sim_speed(float l, float t, float r, float b, float *vx, float *vy);  /* of what is there; 0 = nothing */
void clay_sim_blast(float x, float y, float reach, float speed);
int  clay_sim_count(void);
int  clay_sim_awake(void);
float clay_sim_fastest(void);
int  clay_sim_broken(void);             /* of these, by a mistake in the calculation; should be 0 */
int  clay_sim_lost(void);               /* that fell out of the level               */

/* The pictures of what is to be seen, 64 x 64 each. Calls clay_show for each. */
void clay_sim_draw(int left, int top, int right, int bottom);

/* From the game: the height of the surface in the tile there, or -1 if it is empty; and the picture. */
int  clay_top(int x, int y);
struct PortPicture;
void clay_show(struct PortPicture *picture, int x, int y);

#ifdef __cplusplus
}
#endif
#endif
