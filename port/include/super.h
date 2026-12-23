/* =============================================================================
 * super.h  --  "Super Clay Boy": Klaymen on foot moves like Super Meat Boy
 * =============================================================================
 * An option of the port (super = 1, F9, or PORT_SUPER=1 in tests). The code is
 * in port/cxx/extra/super.cc; port/cxx/patches.py puts these calls into
 * src/cxx/player.cc. When it is off they change nothing. p is the Player.
 * ========================================================================== */
#ifndef PORT_SUPER_H
#define PORT_SUPER_H
#ifdef __cplusplus
extern "C" {
#endif

int  super_wanted(void);            /* the setting                               */
int  super_on(void);                /* and not a recorded demo                   */
void super_tick(void *p);           /* once a frame, before the input            */
void super_turn(void *p);           /* running: turn round at once               */
int  super_ground_step(void *p);    /* how far to go on the ground, 16.16        */
void super_jumped(void *p);         /* he has just taken off                     */
int  super_air_input(void *p);      /* late jumps, jumps off walls; 1 = done     */
void super_air_speed(void *p);      /* steering in the air                       */
void super_rise(void *p);           /* before gravity: let go for a lower jump   */
void super_fall(void *p);           /* after gravity: slide down a wall          */

#ifdef __cplusplus
}
#endif
#endif
