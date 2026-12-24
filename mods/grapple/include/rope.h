/* =============================================================================
 * rope.h  --  a rope with a hook, and swinging on it
 * =============================================================================
 * An option (rope = 1, F3, or PORT_ROPE=1 in tests). The code is in
 * game/rope.cc; patches.py puts these calls into src/cxx. When it is off they
 * change nothing. See README.md.
 * ========================================================================== */
#ifndef ROPE_H
#define ROPE_H
#ifdef __cplusplus
extern "C" {
#endif

int  rope_wanted(void);             /* the setting                               */
int  rope_reach(void);              /* the setting: how long it is, in pixels    */
void rope_tick(void *player);       /* once a frame, before his input            */
void rope_place(void);              /* everything has its place on the screen    */
int  rope_draw(void *context);      /* a SpriteContext; 1 = it was the rope, and is drawn */
void *rope_sprite(unsigned id, void *file);     /* climbing, for levels that do not have it */

#ifdef __cplusplus
}
#endif
#endif
