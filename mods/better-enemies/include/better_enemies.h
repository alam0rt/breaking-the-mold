/* better_enemies.h  --  fixes in how the enemies behave, and where they are called from. */
#ifndef MOD_BETTER_ENEMIES_H
#define MOD_BETTER_ENEMIES_H
#ifdef __cplusplus
extern "C" {
#endif

int better_enemies_wanted(void);        /* the setting */

/* A shot that follows him turns by `other`, the way past angle 0, as it is the shorter one.
 * The original has the sign wrong, and so goes the long way. */
static inline int better_enemies_way(int other, int on) { return on ? other : -other; }

#ifdef __cplusplus
}
#endif
#endif
