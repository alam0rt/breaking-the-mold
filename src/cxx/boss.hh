/*
 * The fields of the five bosses and of the Mage's staff.
 *
 * They are macros because the files that share them derive from different base
 * classes. BOSS_FIELDS starts at 0x10C, after what Foe has.
 */
#ifndef BOSS_HH
#define BOSS_HH

/* 100: for the classes that are not a Foe. */
#define FOE_FIELDS SpawnDef *spawn; u16 timer; u8 hit, gone; Entity *attacker;
/* harm goes with EV_HURT when it touches the player; 2 = harmless. */
#define BOSS_FIELDS u8 harm, hasDebris, p10E[2]; /* 10C */

/* In all of them: level = where to go once it is beaten. */
#define GLENN_FIELDS \
    u8 level, loops, repeats, p113;         /* 110 */ \
    u16 wait; u8 piece, p117; s32 voice;    /* 114, 118 */
#define GUARD_FIELDS \
    u8 level, loops, wait, stun, rolls, open, p116[2]; /* 110 */ \
    s32 speed; u8 steps;                    /* 118 */
#define JOE_FIELDS \
    u8 level, p111; u16 wait;               /* 110 */ \
    u8 ball, turn, hurt, walking; s32 voice; /* 114, 118 */
#define KLOGG_FIELDS \
    SpawnDef *spawn; u16 timer; u8 level, move; /* 100 */ \
    s32 velX; u8 stage, p10D[3];            /* 108 */ \
    s32 voice; u8 piece, p115; u16 quiet;   /* 110 */
#define MAGE_FIELDS(STAFF, SHIELD) \
    u8 loops, harm, open, p113;             /* 110 */ \
    Entity *skulls[6], *held; STAFF *staff; SHIELD *shield; /* 114, 12C */ \
    u8 falls, step, steps, p13B; Point *path; /* 138 */ \
    u8 level, p141[3]; s32 voice;           /* 140 */
#define STAFF_FIELDS \
    u8 count, gone, timer, p103; Entity *skull; /* 100 */ \
    s16 homeX, homeY; u8 fading, harm, p10E[2]; /* 108 */

#endif
