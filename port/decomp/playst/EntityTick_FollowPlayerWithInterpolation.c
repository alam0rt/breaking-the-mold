/* =============================================================================
 * EntityTick_FollowPlayerWithInterpolation.c  --  PC-port bird catch-up tick
 * =============================================================================
 * The Finn subentity's "chasing" tick, installed by
 * FinnSubentityFollowWithDistanceCheck once the bird drifts 0x1F px off its
 * anchor. Per frame it:
 *
 *   1. gates the sprite animation on the +0x10D visible flag (edge-triggered
 *      via +0x10E), entering the animate-and-queue-idle state on the way in;
 *   2. re-enters the turn state whenever its facing disagrees with the owner's;
 *   3. sets a velocity of (target - position) << 13, i.e. 1/8 of the remaining
 *      distance in 16.16, giving the exponential ease-in;
 *   4. integrates that velocity through the 16.16 sub-pixel accumulators at
 *      +0x6C / +0x6E;
 *   5. counts consecutive settled frames at +0x10C and hands back to the cheap
 *      distance-check tick after six of them;
 *   6. re-inherits the owner's scales, re-expressing its position in the new
 *      scale's units (via the move-callback FSM slots) if the scale changed.
 *
 * Transcribed from
 * asm/nonmatchings/finn/EntityTick_FollowPlayerWithInterpolation.s (0x8006E388).
 * ========================================================================== */
#include "common.h"
#include "globals.h"
#include "Game/entity.h"

extern void SetAnimationActive(void *e, u8 active);   /* real C, src/anim.c */
extern void EntitySetState(Entity *e, u32 marker, EntityCallback fn);
extern s16  GetEntityXPosition(Entity *e);            /* real C, src/anim.c */
extern s16  GetEntityYPosition(Entity *e);            /* real C, src/anim.c */
extern void EntityUpdateCallback(Entity *e);          /* port/decomp/entity */
extern void FinnSubentityFollowWithDistanceCheck(Entity *e);

extern u32 FINN_SUB_ANIMATE_MARKER  asm("D_800A5F6C");
extern EntityCallback FINN_SUB_ANIMATE_FN asm("D_800A5F70");
extern u32 FINN_SUB_TURN_MARKER     asm("D_800A5F74");
extern EntityCallback FINN_SUB_TURN_FN    asm("D_800A5F78");

void EntityTick_FollowPlayerWithInterpolation(Entity *e) {
    u8 *tail = (u8 *)e;
    Entity *owner;
    s16 sideOffset;
    s16 targetX, targetY;
    s32 accX, accY;
    s32 scale;

    /* 1. visibility edge -> animation on/off */
    if (tail[0x10D] != 0) {
        if (tail[0x10E] == 0) {
            SetAnimationActive(e, 1);
            ((u8 *)e->spriteContext)[0xA] = 1;
            tail[0x10E] = 1;
            if (tail[0x10F] == 0) {
                EntitySetState(e, FINN_SUB_ANIMATE_MARKER, FINN_SUB_ANIMATE_FN);
            }
        }
    } else if (tail[0x10E] != 0) {
        SetAnimationActive(e, 0);
        ((u8 *)e->spriteContext)[0xA] = 0;
        tail[0x10E] = 0;
    }

    /* 2. facing mismatch -> turn state */
    if (tail[0x74] != ((u8 *)*(Entity **)(tail + 0x100))[0x74]) {
        EntitySetState(e, FINN_SUB_TURN_MARKER, FINN_SUB_TURN_FN);
    }

    /* 3. velocity = 1/8 of the remaining distance, in 16.16 */
    owner = *(Entity **)(tail + 0x100);
    sideOffset = ((u8 *)owner)[0x74] != 0 ? 0x14 : -0x14;
    targetX = (s16)(owner->worldX + sideOffset);
    *(s32 *)(tail + 0x104) = (targetX - e->worldX) << 13;

    owner = *(Entity **)(tail + 0x100);
    targetY = (s16)(owner->worldY + owner->renderOffsetY - 0xA);
    *(s32 *)(tail + 0x108) = (targetY - e->worldY) << 13;

    /* 4. settled-frame counter */
    if (targetX == e->worldX && targetY == e->worldY &&
        *(s32 *)(tail + 0x108) == 0 && *(s32 *)(tail + 0x104) == 0) {
        tail[0x10C]++;
    } else {
        tail[0x10C] = 0;
    }

    /* 5. settled long enough -> back to the cheap distance-check tick */
    if (tail[0x10C] >= 6) {
        e->tickMarker = -0x10000;
        e->tickCallback = (EntityCallback)FinnSubentityFollowWithDistanceCheck;
    }

    /* 6. integrate the 16.16 position accumulators */
    accX = (e->worldX << 16) + *(u16 *)(tail + 0x6C);
    accY = (e->worldY << 16) + *(u16 *)(tail + 0x6E) + *(s32 *)(tail + 0x108);
    *(s16 *)(tail + 0x6E) = (s16)accY;
    accX += *(s32 *)(tail + 0x104);
    e->worldX = (s16)(accX >> 16);
    e->worldY = (s16)(accY >> 16);
    *(s16 *)(tail + 0x6C) = (s16)accX;

    /* 7. inherit the owner's scales; re-express the position if it changed */
    owner = *(Entity **)(tail + 0x100);
    e->scaleRender  = owner->scaleRender;
    e->scaleRender2 = owner->scaleRender;

    owner = *(Entity **)(tail + 0x100);
    scale = owner->scalePowerupX;
    if (scale != e->scalePowerupX) {
        e->worldX = (s16)(((s32)GetEntityXPosition(e) << 16) / scale);
        e->worldY = (s16)(((s32)GetEntityYPosition(e) << 16) / scale);
    }
    e->scalePowerupX = scale;
    e->scalePowerupY = scale;

    EntityUpdateCallback(e);
}
