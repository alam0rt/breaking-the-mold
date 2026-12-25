/* =============================================================================
 * canal.h  --  the water that Finn swims in
 * =============================================================================
 * The levels with the submarine are seen from above: canals between walls that go
 * down into the dark. The game draws no water in them. Here there is some: a height
 * and a current for each place in all canals of the level (pc/canal_sim.c). Water is
 * only moved, never made, and cannot leave through a wall, so it piles up, runs back
 * and sloshes by itself. game/canal.cc draws it as a net in space, with the eye where
 * it is for the walls, and lets it and the things in it push each other.
 *
 * Places are pixels of the level, speeds are pixels in a step.
 * ========================================================================== */
#ifndef CANAL_H
#define CANAL_H
#ifdef __cplusplus
extern "C" {
#endif

int  canal_wanted(void);                /* the settings                             */
int  canal_push_wanted(void);           /* Klaymen is moved by it too               */

/* Where the water is: `open` has one byte for each pixel, 0 = wall. */
void canal_make(const unsigned char *open, int left, int top, int width, int height);
void canal_forget(void);
int  canal_there(void);
int  canal_open_at(float x, float y);

/* ---- what acts on it ------------------------------------------------------- */
/* Something round with this speed, that takes the water with it: 0 to 1. */
void canal_drag(float x, float y, float vx, float vy, float radius, float grip);
/* Water is thrown out from here on all sides. Can be called when there is none. */
void canal_splash(float x, float y, float radius, float force);

/* ---- what it does ----------------------------------------------------------- */
typedef struct CanalPlace { float height, slopeX, slopeY, flowX, flowY, foam; } CanalPlace;
void canal_at(float x, float y, CanalPlace *to);
void canal_step(void);
/* The surface as a net, with a point at each corner of a cell from left, top on (which are on
 * the grid). The eye is above eyeX, eyeY, in the middle of the picture. Returns how much of
 * index it has filled: six for each cell. */
enum { CANAL_CELL = 4 };
struct NetPoint;
int  canal_net(struct NetPoint *points, unsigned *index, int left, int top, int across, int down, float eyeX, float eyeY);
int  canal_trace(void);                 /* PORT_TRACE_WATER=1                       */
void canal_log(const char *what, float x, float y, float vx, float vy, int n);

/* ---- the game's side -------------------------------------------------------- */
void canal_begin(void);                 /* a stage begins: still water */
void canal_frame(void);

#ifdef __cplusplus
}
#endif
#endif
