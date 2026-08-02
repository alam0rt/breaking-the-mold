/* =============================================================================
 * CheckpointSwampTickCallback.c  --  PC-port swamp checkpoint tick
 * =============================================================================
 * Functional-C body for CheckpointSwampTickCallback
 * (asm/nonmatchings/pickups/CheckpointSwampTickCallback.s, 0x214).
 * Per-frame: while off the player's collision box the checkpoint re-arms
 * (+0x121). When armed and the player touches it (collision event 0x100A),
 * it transitions to the activate state (first touch: D_800A59C0/C4;
 * re-touch after activation +0x120: D_800A59B8/BC), stores its world
 * position -- run through the moveCallbackX/Y transform slots -- into the
 * GameState respawn point (gs +0x116/+0x118, unaligned pair) and sets the
 * checkpoint-live flag (gs +0x161). Always ends with the decor tick.
 *
 * The ROM tests CollisionCheckWrapper's $v0, which is the passthrough of
 * DispatchEventToCollidingEntity's result (the wrapper is void in C); the
 * port inlines the wrapper to keep the return value.
 * ========================================================================== */
#include "common.h"
#include "globals.h"

extern u32 D_800A59B8, D_800A59BC;   /* re-activate state pair */
extern u32 D_800A59C0, D_800A59C4;   /* first-activate state pair */
extern u8 CheckEntityBoxCollision(void *entity, u16 collisionMask);
extern void CalculateEntityScreenBounds(void *entity);
extern s32 DispatchEventToCollidingEntity(void *gs, u32 minCorner, u32 maxCorner,
                                          u32 mask, u32 eventId, u32 arg,
                                          void *src);
extern void EntitySetState(void *entity, u32 newMarker, u32 newCallback);
extern s16 TransformXCoord(void *e, s16 val);
extern s16 TransformYCoord(void *e, s16 val);
extern void DecorEntityTickWithOffscreenCheck(void *entity);

void CheckpointSwampTickCallback(void *entity) {
    u8 *e = (u8 *)entity;
    u8 *gs = (u8 *)g_pGameState;

    if (CheckEntityBoxCollision(e, 2) != 0) {
        s32 hit = 0;
        if (e[0x121] != 0) {
            CalculateEntityScreenBounds(e);
            hit = DispatchEventToCollidingEntity(g_pGameState,
                                                 *(u32 *)(e + 0x48),
                                                 *(u32 *)(e + 0x4C),
                                                 2, 0x100A, 0, e);
        }
        if (hit != 0) {
            u16 cx, cy;
            if (e[0x120] != 0) {
                EntitySetState(e, D_800A59B8, D_800A59BC);
            } else {
                EntitySetState(e, D_800A59C0, D_800A59C4);
            }
            cx = (u16)TransformXCoord(e, (s16)*(u16 *)(e + 0x68));
            cy = (u16)TransformYCoord(e, (s16)*(u16 *)(e + 0x6A));
            /* unaligned 4-byte respawn-point store on PSX (swl/swr) */
            *(u16 *)(gs + 0x116) = cx;
            *(u16 *)(gs + 0x118) = cy;
            gs[0x161] = 1;
            e[0x120] = 1;
            e[0x121] = 0;
        }
    } else {
        e[0x121] = 1;
    }
    DecorEntityTickWithOffscreenCheck(e);
}
