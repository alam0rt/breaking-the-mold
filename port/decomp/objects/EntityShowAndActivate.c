/* =============================================================================
 * EntityShowAndActivate.c  --  PC-port platform activation state
 * =============================================================================
 * Functional-C body for EntityShowAndActivate
 * (asm/nonmatchings/enemies/EntityShowAndActivate.s, 0xDC).
 * One-shot state entered when a hidden platform is triggered: nudges the
 * world position by the +0x10C/+0x10E offsets, marks the sprite context
 * visible (+0xA), installs the live tick (EntityUpdateWithSpawnDataCheck)
 * and event (EntitySimpleEventPassthrough_V2) FSM slots, reloads the sprite
 * from the config data (+0x100), and arms the +0x98 aux slot with
 * InitEntityWithTypeBasedTimer.
 * ========================================================================== */
#include "common.h"
#include "globals.h"

extern void EntityUpdateWithSpawnDataCheck(void);
extern void EntitySimpleEventPassthrough_V2(void);
extern void InitEntityWithTypeBasedTimer(void);
extern void SetEntitySpriteId(void *entity, u32 spriteId, u16 flags);

void EntityShowAndActivate(void *entity) {
    u8 *e = (u8 *)entity;
    u8 *ctx;

    *(u16 *)(e + 0x6A) += *(s16 *)(e + 0x10E);
    *(u16 *)(e + 0x68) += *(s16 *)(e + 0x10C);
    ctx = *(u8 **)(e + 0x34);
    ctx[0xA] = 1;
    *(s32 *)(e + 0x0) = 0;
    *(s16 *)(e + 0x2) = -1;
    *(void **)(e + 0x4) = (void *)EntityUpdateWithSpawnDataCheck;
    *(s32 *)(e + 0x8) = 0;
    *(s16 *)(e + 0xA) = -1;
    *(void **)(e + 0xC) = (void *)EntitySimpleEventPassthrough_V2;
    SetEntitySpriteId(e, **(u32 **)(e + 0x100), 1);
    *(s32 *)(e + 0x98) = 0;
    *(s16 *)(e + 0x9A) = -1;
    *(void **)(e + 0x9C) = (void *)InitEntityWithTypeBasedTimer;
}
