/* =============================================================================
 * CreateRunnPlayerEntity.c  --  PC-port Runn (ride-on vehicle) player entity
 * =============================================================================
 * Ctor for the Runn vehicle the player mounts on level 15. Sprite base at
 * z 0x3E8, the vehicle collision vtable, an SPU voice handle slot (+0x10C,
 * -1 = no voice yet) and the owner/parent link at +0x100, then the sound +
 * steering tick and the vertical-movement render slot, finally the idle FSM
 * state (D_800A5FFC/D_800A6000 -> RunnSetIdleState, src/vehicle.c).
 *
 * Transcribed from asm/nonmatchings/vehicle/CreateRunnPlayerEntity.s
 * (0x80073934). Stubbing this ctor segfaulted level 15 on the first tick.
 * ========================================================================== */
#include "common.h"
#include "globals.h"
#include "Game/entity.h"
#include <stdint.h>

extern void InitEntityWithSprite(void *entity, s32 spawnData, s16 zOrder, s16 worldX, s16 worldY);
extern void EntitySetState(Entity *e, u32 marker, EntityCallback fn);
extern void EntityTick_ScaledSpriteWithSound(u8 *e);   /* real C, src/vehicle.c */
extern void RunnVerticalMovementUpdate(void);          /* still-asm (weak stub) */

extern u8 VT_RUNN[] asm("D_80011DB4");
extern u32 D_8009CADC[];                               /* sprite list, src/vehicle.c */

extern u32 RUNN_IDLE_STATE_MARKER   asm("D_800A5FFC");
extern EntityCallback RUNN_IDLE_STATE_CALLBACK asm("D_800A6000");

Entity *CreateRunnPlayerEntity(Entity *e, void *owner, s16 x, s16 y) {
    u8 *tail = (u8 *)e;

    InitEntityWithSprite(e, (s32)(uintptr_t)D_8009CADC, 0x3E8, x, y);
    e->collisionVtable = VT_RUNN;
    *(s32 *)(tail + 0x10C) = -1;     /* SPU voice handle: none yet */
    e->allocSize = 0x3E8;
    *(void **)(tail + 0x100) = owner;
    *(s32 *)(tail + 0x104) = 0;
    tail[0x108] = 0;

    e->tickMarker = -0x10000;
    e->tickCallback = (EntityCallback)EntityTick_ScaledSpriteWithSound;

    e->renderMarker = -0x10000;
    e->renderCallback = (EntityCallback)RunnVerticalMovementUpdate;

    EntitySetState(e, RUNN_IDLE_STATE_MARKER, RUNN_IDLE_STATE_CALLBACK);
    return e;
}
