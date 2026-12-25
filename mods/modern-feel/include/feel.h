/* =============================================================================
 * feel.h  --  Klaymen on foot moves like in a modern platformer
 * =============================================================================
 * An option (modern_feel = 1, F9, or PORT_FEEL=1 in tests). The code is in
 * game/feel.cc; patches.py puts these calls into src/cxx/player.cc. When it is
 * off they change nothing. p is the Player.
 * ========================================================================== */
#ifndef FEEL_H
#define FEEL_H
#ifdef __cplusplus
extern "C" {
#endif

int  feel_wanted(void);             /* the setting                               */
int  feel_on(void);                 /* and not a recorded demo                   */
void feel_tick(void *p);            /* once a frame, before the input            */
void feel_turn(void *p);            /* running: turn round at once               */
int  feel_ground_step(void *p);     /* how far to go on the ground, 16.16        */
void feel_forget(void);         /* a stage begins: he may be where the last one was in memory */
void feel_jumped(void *p);          /* he has just taken off                     */
int  feel_double_jump(void);        /* the setting                               */
int  feel_air_jump(void *p);        /* after an edge, or once more in the air; 1 = done */
int  feel_early_jump(void *p);      /* he lands: was jump pressed just before?   */
void feel_air_speed(void *p);       /* steering in the air                       */
void feel_rise(void *p);            /* before gravity: short jumps, corners      */
int  feel_gravity(void *p);         /* 16.16 a frame                             */

/* His weight. */
int  feel_weight(void);             /* the setting: 0, 1 or 2                    */
int  feel_slide(void *p);           /* standing: pixels he still slides          */
int  feel_skids(void *p);           /* too fast to stand still                   */
void feel_shape(void *entity, int footX, int footY);    /* every entity, once it is placed; on the screen */
int  feel_camera(void);             /* pixels to move the camera down            */

/* The puff of dust that only one level has, under a number that is no asset's. */
#define FEEL_DUST 0xFEE1D057u
void *feel_dust(void);              /* the sprite, read from the disc once; or 0 */

#ifdef __cplusplus
}
#endif
#endif
