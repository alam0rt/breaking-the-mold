/* =============================================================================
 * InitEntity_PathDecor2.c  --  PC-port path-following decor with collision SFX
 * =============================================================================
 * Ctor for the second path-decor entity type (level 19). Sprite-list base +
 * path-decor motion, then the collision-tick callback and the
 * DecorSetRandomTimer FSM state, seeded with a random 8..0x47 countdown at
 * +0x120 so a cluster of these doesn't animate in lockstep.
 *
 * Transcribed from asm/nonmatchings/pickups/InitEntity_PathDecor2.s
 * (0x8002F870). Stubbing this ctor segfaulted level 19 on the first tick.
 * ========================================================================== */
#include "common.h"
#include "globals.h"
#include "Game/entity.h"
#include <stdint.h>

extern void InitEntityWithSprite(void *entity, s32 spawnData, s16 zOrder, s16 worldX, s16 worldY);
extern void InitPathFollowingDecorEntity(void *e, void *data, u8 flag);
extern void EntitySetState(Entity *e, u32 marker, EntityCallback fn);
extern void DecorCollisionTickWithSpawnAndSound(void); /* still-asm (weak stub) */
extern int rand(void);

extern u8 VT_PATH_DECOR[]        asm("D_80010870");
extern u8 VT_PATH_DECOR2[]       asm("D_80010690");

extern u32 D_8009B228[];         /* sprite list, sprite_def_lists.c */

extern u32 DECOR_RANDOM_TIMER_STATE_MARKER   asm("D_800A59C8");
extern EntityCallback DECOR_RANDOM_TIMER_STATE_CALLBACK asm("D_800A59CC");

Entity *InitEntity_PathDecor2(Entity *e, u8 *spawn) {
    u8 *tail = (u8 *)e;

    InitEntityWithSprite(e, (s32)(uintptr_t)D_8009B228, 0x3DE,
                         *(s16 *)(spawn + 8), *(s16 *)(spawn + 10));
    e->collisionVtable = VT_PATH_DECOR;
    InitPathFollowingDecorEntity(e, spawn, 0);
    e->collisionVtable = VT_PATH_DECOR2;

    e->tickMarker = -0x10000;
    e->tickCallback = (EntityCallback)DecorCollisionTickWithSpawnAndSound;

    EntitySetState(e, DECOR_RANDOM_TIMER_STATE_MARKER,
                   DECOR_RANDOM_TIMER_STATE_CALLBACK);

    tail[0x120] = (u8)((rand() & 0x3F) + 8);
    return e;
}
