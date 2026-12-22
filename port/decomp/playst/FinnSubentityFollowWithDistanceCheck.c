/* =============================================================================
 * FinnSubentityFollowWithDistanceCheck.c  --  PC-port bird follow tick
 * =============================================================================
 * Per-frame tick for a Finn subentity (the yellow bird) that snaps to its
 * owner. The anchor point is the same one CreateYellowBirdEntity spawns at:
 * 0x14 px to the side the owner faces, 0xA px above the owner's render offset.
 *
 * While the bird is within 0x1F px of that anchor on both axes it just holds
 * position; once either axis drifts further it hands over to
 * EntityTick_FollowPlayerWithInterpolation, which eases it back. Either way it
 * re-inherits the owner's four scale fields so it shrinks and grows with the
 * player, then runs the standard entity update.
 *
 * Transcribed from asm/nonmatchings/finn/FinnSubentityFollowWithDistanceCheck.s
 * (0x8006E77C). As with the ctor, the ROM copies the owner's whole render
 * bounds block to the stack to read one field; this reads it directly.
 * ========================================================================== */
#include "common.h"
#include "globals.h"
#include "Game/entity.h"

extern void EntityUpdateCallback(Entity *e);                     /* port/decomp/entity */
extern void EntityTick_FollowPlayerWithInterpolation(void);      /* still-asm (weak stub) */

void FinnSubentityFollowWithDistanceCheck(Entity *e) {
    u8 *tail = (u8 *)e;
    Entity *owner = *(Entity **)(tail + 0x100);
    s16 sideOffset;
    s16 targetX, targetY;
    s16 dx, dy;

    sideOffset = ((u8 *)owner)[0x74] != 0 ? 0x14 : -0x14;
    targetX = (s16)(owner->worldX + sideOffset);
    owner = *(Entity **)(tail + 0x100);
    targetY = (s16)(owner->worldY + owner->renderOffsetY - 0xA);

    dx = e->worldX < targetX ? (s16)(targetX - e->worldX) : (s16)(e->worldX - targetX);
    dy = e->worldY < targetY ? (s16)(targetY - e->worldY) : (s16)(e->worldY - targetY);

    if (!(dx < 0x1F && dy < 0x1F)) {
        e->tickMarker = -0x10000;
        e->tickCallback = (EntityCallback)EntityTick_FollowPlayerWithInterpolation;
    }

    owner = *(Entity **)(tail + 0x100);
    e->scaleRender  = owner->scaleRender;
    e->scaleRender2 = owner->scaleRender;
    owner = *(Entity **)(tail + 0x100);
    e->scalePowerupX = owner->scalePowerupX;
    e->scalePowerupY = owner->scalePowerupX;

    EntityUpdateCallback(e);
}
