/* =============================================================================
 * CreateYellowBirdEntity.c  --  PC-port yellow-bird Finn subentity constructor
 * =============================================================================
 * Builds the yellow bird that trails the player on level 18. It is a Finn
 * subentity: the owner goes at +0x100, the follow tick is
 * FinnSubentityFollowWithDistanceCheck, and both coordinate slots scale with
 * the owner (ScaleX/YByEntityScale) so the bird shrinks with the shrink powerup.
 *
 * All four scale fields (+0x50..+0x5C) take the same value: 0x8000 while the
 * player is shrunk, otherwise the level's camera scroll scale. The bird spawns
 * 0x14 px to the side the owner faces and 0xA px above the owner's render
 * offset, then enters its idle state (D_800A5F64/68).
 *
 * Transcribed from asm/nonmatchings/finn/CreateYellowBirdEntity.s (0x8006E1D8).
 * The ROM copies the owner's whole +0x38..+0x40 render-bounds block to the
 * stack just to read renderOffsetY out of it; this reads the field directly.
 * ========================================================================== */
#include "common.h"
#include "globals.h"
#include "Game/entity.h"
#include "Game/player_state.h"
#include <stdint.h>

extern void InitEntityWithSprite(void *entity, s32 spawnData, s16 zOrder, s16 worldX, s16 worldY);
extern void EntitySetState(Entity *e, u32 marker, EntityCallback fn);
extern s32  ScaleXByEntityScale(Entity *entity, s16 value);  /* real C, src/entity.c */
extern s32  ScaleYByEntityScale(Entity *entity, s16 value);  /* real C, src/entity.c */
extern void FinnSubentityFollowWithDistanceCheck(void);      /* still-asm (weak stub) */

extern u8 FINN_SUBENTITY_VTABLE_1784[] asm("D_80011784");
extern u32 D_8009C3C4[];                        /* sprite list, sprite_def_lists.c */
extern PlayerState *PLAYER_STATE_DATA asm("D_800A597C");

extern u32 YELLOW_BIRD_IDLE_MARKER      asm("D_800A5F64");
extern EntityCallback YELLOW_BIRD_IDLE_FN asm("D_800A5F68");

Entity *CreateYellowBirdEntity(Entity *e, Entity *owner) {
    u8 *tail = (u8 *)e;
    s32 scale;
    s16 sideOffset;

    InitEntityWithSprite(e, (s32)(uintptr_t)D_8009C3C4, 0x3E7, 0, 0);
    e->collisionVtable = FINN_SUBENTITY_VTABLE_1784;
    tail[0x10D] = 1;
    tail[0x10E] = 1;
    *(Entity **)(tail + 0x100) = owner;
    e->allocSize = 0x3E9;

    e->tickMarker = -0x10000;
    e->tickCallback = (EntityCallback)FinnSubentityFollowWithDistanceCheck;

    e->moveMarkerX = -0x10000;
    e->moveCallbackX = (EntityCoordCallback)ScaleXByEntityScale;
    e->moveMarkerY = -0x10000;
    e->moveCallbackY = (EntityCoordCallback)ScaleYByEntityScale;

    scale = PLAYER_STATE_DATA->shrink_mode != 0 ? 0x8000
                                                : (s32)g_pGameState->camera_scroll_speed;
    e->scalePowerupX = scale;
    e->scalePowerupY = scale;
    e->scaleRender   = scale;
    e->scaleRender2  = scale;

    owner = *(Entity **)(tail + 0x100);
    *(s32 *)(tail + 0x104) = 0;
    *(s32 *)(tail + 0x108) = 0;
    e->velocityX = 0;
    e->velocityY = 0;
    tail[0x10C] = 0;

    sideOffset = ((u8 *)owner)[0x74] != 0 ? 0x14 : -0x14;
    e->worldX = (s16)(owner->worldX + sideOffset);

    owner = *(Entity **)(tail + 0x100);
    e->worldY = (s16)(owner->worldY + owner->renderOffsetY - 0xA);

    EntitySetState(e, YELLOW_BIRD_IDLE_MARKER, YELLOW_BIRD_IDLE_FN);
    return e;
}
