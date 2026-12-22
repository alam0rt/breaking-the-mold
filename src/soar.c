/*
 * src/cxx/soar.cc holds this file as C++ classes (all but the private base-class
 * copies at the end) and every function matches. The functions still written in
 * C here are the ones the PC port compiles.
 */
#include "common.h"
#include "functions.h"
#include "Game/callback_slot.h"
#include "Game/fsm_dispatch.h"
#include "Game/finn_entities.h"
#include "globals.h"
#include "Game/playdtor_entities.h"
#include "Game/entity.h"
#include "Game/entity_events.h"
extern void ApplyAnimationPositionOffsets(Entity *e);
extern void EntityUpdateCallback(Entity *e);
extern void FinnExitMoveRightTickCallback(Entity *e);

INCLUDE_ASM("build/cxx", InitEntity_FinnSpawnCountdown); /* src/cxx/soar.cc */

/* Per-frame tick: decrements the u8 spawn-countdown at +0x100. When it
 * reaches 0, swaps the entity's render slot to FinnExitMoveRightTickCallback
 * (the post-spawn movement driver). Also pins the entity as the current
 * player-entity pointer so HUD/camera routines see it. */
void FinnSpawnCountdownTickCallback(FinnSpawnCountdownEntity *e) {
    PadSlot slot;
    s16 m1;
    EntityCallback fn;

    g_pGameState->player_entity_ptr = e;
    if (e->spawnCountdown != 0) {
        e->spawnCountdown--;
        if (e->spawnCountdown == 0) {
            fn = FinnExitMoveRightTickCallback;
            m1 = -1;
            do {} while (0);
            slot.s.markerLo = 0;
            slot.s.markerHi = m1;
            slot.s.fn = fn;
            *(CallbackSlot *)&e->sprite.base.renderMarker = slot.s;
        }
    }
    EntityUpdateCallback((Entity *)e);
}

/* Per-frame tick after Finn has spawned: shoves the entity 5 pixels to
 * the right each frame and, once it crosses (camera_limit_x - 0xA0)
 * (the right edge of the level minus a screen-width's worth of pixels),
 * clears its own render slot to remove the post-exit sprite from the
 * frame buffer chain. */
void FinnExitMoveRightTickCallback(Entity *e) {
    PaddedSlotPair slot;

    e->worldX += 5;
    if (e->worldX >= g_pGameState->camera_limit_x - 0xA0) {
        slot.s[0].markerLo = 0;
        slot.s[0].markerHi = 0;
        slot.s[0].fn = NULL;
        *(CallbackSlot *)&e->renderMarker = slot.s[0];
    }
}

INCLUDE_ASM("build/cxx", InitEntity_FinnScaledSprite); /* src/cxx/soar.cc */

void RunnRender_AnimOffsetWithSlide(SpriteEntity *e) {
    ApplyAnimationPositionOffsets((Entity *)e);
    if (e->currentFrame < 0x11) {
        e->base.worldX += 5;
    }
}

INCLUDE_ASM("build/cxx", RunnEvent_CutsceneDebrisAndLevel); /* src/cxx/soar.cc */

INCLUDE_ASM("build/cxx", CreateSoarPlayerEntity); /* src/cxx/soar.cc */
extern void PlatformState_SetBounceAndHideSprite();
u32 D_800A5F9C[2] asm("D_800A5F9C") = {0x32444E45, 0x00000000};
u32 D_800A5FA4 asm("D_800A5FA4") = 0xFFFF0000;
EntityCallback D_800A5FA8 asm("D_800A5FA8") = (EntityCallback)PlatformState_SetBounceAndHideSprite;

extern u8 ENTITY_SPU_STOP_AT10C_VTABLE[] asm("D_80011D34");

/* Entity destructor referenced from the +0x0C slot of vtable D_80011D34
 * (playst rodata). Swaps the entity vtable to the teardown vtable D_80011D34,
 * stops the SPU voice handle stored at +0x10C, runs the shared destroy/free
 * path, and additionally returns the allocation to the BLB heap when flag
 * bit 0 is set. One of four `EntityDestructor_WithSPU*` variants — the
 * "At10c" suffix names the SPU-voice field offset.
 *
 * Splat-assigned filename "playdtor" is positional (this fn sits just after
 * the playst module) — NOT confirmed as the PlayerDestroy callback. Per
 * docs/symbol_addrs, PlayerDestroy's destructor is
 * `EntityDestructor_WithSPUVoiceStop` @ 0x80059B58, a different function. */
void EntityDestructor_WithSPUVoiceStopAt10c(EntityWithSpuVoiceAt10c *entity, u32 flags) {
    entity->sprite.base.collisionVtable = ENTITY_SPU_STOP_AT10C_VTABLE;
    StopSPUVoice(entity->spuVoice);
    DestroyEntityAndFreeMemory(&entity->sprite, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, entity, 0, 0);
    }
}

extern s32 PlatformEntityOnCollision(Entity *entity, u32 event, u32 arg2, u32 arg3);

/*
 * CalcEntityYFromTileCollision @ 0x80071048
 *
 * Adjusts entity Y onto the tile slope beneath one of its bbox
 * anchors. Dispatches through the two entity callback tables at
 * +0x26/0x28 and +0x2E/0x30 (count <= 0 -> single fn pointer, count > 0
 * -> table of (fn,arg) pairs indexed by count) and ultimately calls
 * GetSlopeHeightAtSubpixel on the active GameState.
 */
INCLUDE_ASM("build/cxx", CalcEntityYFromTileCollision); /* src/cxx/soar.cc */

/*
 * CheckEntityNearTileY @ 0x80071228
 *
 * Predicate counterpart to CalcEntityYFromTileCollision: returns
 * whether the entity is within a threshold of the slope-tile Y under
 * its bbox anchor points. Same callback-table dispatch shape, also
 * routed through GetSlopeHeightAtSubpixel.
 */
INCLUDE_ASM("build/cxx", CheckEntityNearTileY); /* src/cxx/soar.cc */

/*
 * PlatformTick_MainWithSoundAndTimers @ 0x800713F4
 *
 * Per-frame tick for SOAR/vehicle "platform" players (SoarPlayerEntity
 * field offsets are visible: 0x11E stateReturnTimer, 0x120
 * levelLoadTimer, 0x11B jumpHoldTimer, 0x11C pendingLevelLoadId,
 * 0x11D inputEnabled). Pans the looping voice via
 * UpdateEntitySoundPanning, decrements the three timers (latching
 * pendingLevelLoadId into GameState+0x148 when levelLoadTimer hits 0),
 * runs the bbox callback chain, then dispatches
 * PlatformEntityProcessInput (if inputEnabled),
 * PlatformEntityCheckTriggerZones, and EntityUpdateCallback.
 */
INCLUDE_ASM("build/cxx", PlatformTick_MainWithSoundAndTimers); /* src/cxx/soar.cc */

/*
 * PlatformEntityOnCollision @ 0x80071560
 *
 * Vehicle-player collision event handler. On masked event 0x100F runs
 * the bbox callback chain and stores adjusted X/Y back into worldX
 * (0x68) and worldY (0x6A); on 0x1000 transitions to the death/hit
 * state pair at gp-rel D_800A5FBC/D_800A5FC0 via EntitySetState. Other
 * events fall through and return 0.
 */
INCLUDE_ASM("build/cxx", PlatformEntityOnCollision); /* src/cxx/soar.cc */

/*
 * PlatformEvent_CollisionAndQueue @ 0x800716F0
 *
 * Thin wrapper around PlatformEntityOnCollision. After delegating it
 * also drains the entity's deferred callback queue when the masked
 * event is 2 (post-tick / state-ready notification). Returns the
 * underlying handler's result in both paths.
 */
s32 PlatformEvent_CollisionAndQueue(Entity *entity, u32 event, u32 arg2, u32 arg3) {
    s32 result;
    u32 maskedEvent = event & 0xFFFF;
    result = PlatformEntityOnCollision(entity, maskedEvent, arg2, arg3);
    if (maskedEvent == EVT_ANIM_END) {
        EntityProcessCallbackQueue(entity);
        return result;
    }
    return result;
}

/*
 * PlatformEvent_QueueOnAnimReady @ 0x8007174C
 *
 * Minimal vehicle-state event handler: only drains the entity's pending
 * callback queue when the masked event is 2 (state/animation-ready),
 * and always returns 0. Used by RUNN/SOAR substates whose sole behavior
 * is reacting to that notification. "AnimReady" is a guess - event 2 is
 * the generic post-tick wakeup, not strictly animation.
 */
s32 PlatformEvent_QueueOnAnimReady(Entity *entity, u32 event) {
    if ((event & 0xFFFF) == EVT_ANIM_END) {
        EntityProcessCallbackQueue(entity);
    }
    return 0;
}

/*
 * FinnAdvanceXByVelocity @ 0x80071778
 *
 * Advances the entity's worldX via its 16.16 fixed-point sub-pixel
 * accumulator: packs worldX:fracX into a 32-bit position, adds the
 * velocity word stored at entity+0x104 (FinnPlayerEntity.velocityX
 * shape), and splits the result back into worldX (upper 16) and fracX
 * (lower 16).
 */
void FinnAdvanceXByVelocity(FinnPlayerEntity *entity) {
    s32 pos = ((s32)entity->sprite.base.worldX << 16) +
              (u16)entity->sprite.base.velocityX +
              (s32)entity->wakeEntity_or_velocityX;
    entity->sprite.base.worldX = pos >> 16;
    entity->sprite.base.velocityX = (s16)pos;
}

/*
 * PlatformEntityTickMoving @ 0x800717A0
 *
 * Vehicle "moving" physics tick: probes ground/wall geometry by calling
 * EntityApplyMovementCallbacks at several Y offsets below the entity
 * (-0xF, -0x10, -0x20, -0x30, -0x40, -0x7, ...). When any probe returns
 * the sentinel material 0xB5 (out-of-bounds / death), transitions via
 * EntitySetState into the death/respawn state pair at gp-rel
 * D_800A5FBC/D_800A5FC0.
 */
INCLUDE_ASM("build/cxx", PlatformEntityTickMoving); /* src/cxx/soar.cc */

/*
 * PlatformSpeedRampTick @ 0x80071A30
 *
 * Speed-ramp wrapper around PlatformEntityTickMoving. Each tick adjusts
 * the velocity accumulator at entity+0x104: while marker at +0x110 is
 * < 0x100, it ramps up by 0x4000/tick capped at 0x80000; otherwise it
 * bleeds down by 0x8000/tick with a 0x50000 floor. Then chains into
 * PlatformEntityTickMoving for the actual movement pass.
 */
INCLUDE_ASM("build/cxx", PlatformSpeedRampTick); /* src/cxx/soar.cc */

/*
 * RunnPhysicsAndTileCollisionTick @ 0x80071AD4
 *
 * Soar's flight: moves, applies lift or gravity, dies on tile 0xB5 or below the
 * level, and lands on solid ground at or just ahead of the player. It used to be
 * cut into five "functions" here; they were branch targets inside this one.
 */
INCLUDE_ASM("build/cxx", RunnPhysicsAndTileCollisionTick); /* src/cxx/soar.cc */

void RunnRender_ApplyGravityAndVelocity(u8 *arg) {
    register u8 *e PSX_REG("$5") = arg;
    s32 accX = ((s32)*(s16 *)(e + 0x68) << 16) + *(u16 *)(e + 0x6C);
    s32 accY = ((s32)*(s16 *)(e + 0x6A) << 16) + *(u16 *)(e + 0x6E);
    s32 grav = *(s32 *)(e + 0x108) + 0x5000;
    *(s32 *)(e + 0x108) = grav;
    if (0x80000 < grav) {
        *(s32 *)(e + 0x108) = 0x80000;
    }
    accX += *(s32 *)(e + 0x104);
    accY += *(s32 *)(e + 0x108);
    *(s16 *)(e + 0x6A) = accY >> 16;
    *(s16 *)(e + 0x68) = accX >> 16;
    *(u16 *)(e + 0x6E) = accY;
    *(u16 *)(e + 0x6C) = accX;
}

INCLUDE_ASM("build/cxx", PlatformEntityProcessInput); /* src/cxx/soar.cc */

INCLUDE_ASM("build/cxx", PlatformEntityCheckTriggerZones); /* src/cxx/soar.cc */

INCLUDE_ASM("build/cxx", PlatformStateInit_ResumeWithSound); /* src/cxx/soar.cc */

void PlatformState_StopSound(u8 *e) {
    StopSPUVoice(*(s32 *)(e + 0x10C));
    *(s32 *)(e + 0x10C) = -1;
}

INCLUDE_ASM("build/cxx", PlatformStateInit_BounceWithGravity); /* src/cxx/soar.cc */

INCLUDE_ASM("build/cxx", PlatformStateInit_IdleNoGravity); /* src/cxx/soar.cc */

INCLUDE_ASM("build/cxx", PlatformState_SetBounceAndHideSprite); /* src/cxx/soar.cc */

INCLUDE_ASM("build/cxx", SoarStateInit_BeginFlightMode); /* src/cxx/soar.cc */

INCLUDE_ASM("build/cxx", SoarState_BeginFlight); /* src/cxx/soar.cc */

extern void SendMessageToPlayer(void *gs, s32 a, s32 b, s32 c, s32 d);
void PlatformState_EnablePlayerInput(u8 *e) {
    e[0x11D] = 1;
    SendMessageToPlayer(g_pGameState, 4, 0x100F, 0, 0);
}

INCLUDE_ASM("build/cxx", PlatformStateInit_LandFromFlight); /* src/cxx/soar.cc */

INCLUDE_ASM("build/cxx", RunnEntityDamageEffect); /* src/cxx/soar.cc */

/* RunnState_DeathAdvanceLevel @ 0x80072FC4 - clears the tick and render
 * callbacks and sets gs+0x146. */
INCLUDE_ASM("build/cxx", RunnState_DeathAdvanceLevel); /* src/cxx/soar.cc */

INCLUDE_ASM("build/cxx", EntityEnterAnimatedIdleState); /* src/cxx/soar.cc */

INCLUDE_ASM("build/cxx", PlatformStateInit_FadeAndTimer); /* src/cxx/soar.cc */

/* Accessors for the input pointer at +0x100, and a tile test; nothing calls
 * them (the tile test is inlined where it is used). */
void *SoarGetInput(u8 *e) {
    return *(void **)(e + 0x100);
}

void SoarSetInput(u8 *e, void *input) {
    *(void **)(e + 0x100) = input;
}

s32 SoarIsSolidTile(u8 *e, u8 tile) {
    return tile != 0 && tile < 0x3C;
}

extern u8 D_80011D54[];
void RunnDestroyCallback_Vtable0x80011d54(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_80011D54;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

INCLUDE_ASM("build/cxx", RunnDestroyCallback_Vtable0x80011d74); /* src/cxx/soar.cc */

void NopStub_800732c4(void) {
}

void NopStub_800732cc(void) {
}

extern u8 D_80011D94[];
extern void FreeEntityNoTeardown_80073308(u8 *e, s32 arg);
void RunnDestroyCallback_Simple(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_80011D94;
    if (flags & 1) {
        FreeEntityNoTeardown_80073308(e, 0x1C);
    }
}

void FreeEntityNoTeardown_80073308(u8 *e, s32 arg) {
    FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
}

/* vehicle .sdata (0x800A5FAC..0x800A603C): {marker=0xFFFF0000, callback}
 * descriptor pairs for the Soar / Runn / Platform / Finn vehicle state machines,
 * with two "END2" (0x32444E45) sentinel+pad terminators embedded mid-table.
 * Migrated from the pooled asm sdata blob (sdata-under-split Phase 4). Address
 * order == declaration order (cc1 2.7.2 emits initialized .sdata in decl order).
 * Consumed only by unmatched asm; all entries use their D_ names. D_800A6010
 * and D_800A6038 point at RunnSetInitState / FinnSetInitState (state installers
 * carved out of their predecessors' glued .s; see symbol_addrs.txt). */
extern void EntityEnterAnimatedIdleState();
extern void SoarStateInit_BeginFlightMode();
extern void RunnEntityDamageEffect();
extern void PlatformStateInit_IdleNoGravity();
extern void RunnState_DeathAdvanceLevel();
extern void PlatformStateInit_BounceWithGravity();
extern void PlatformStateInit_LandFromFlight();
extern void PlatformState_StopSound();
extern void PlatformState_EnablePlayerInput();
u32 D_800A5FAC asm("D_800A5FAC") = 0xFFFF0000;
EntityCallback D_800A5FB0 asm("D_800A5FB0") = (EntityCallback)EntityEnterAnimatedIdleState;
u32 D_800A5FB4 asm("D_800A5FB4") = 0xFFFF0000;
EntityCallback D_800A5FB8 asm("D_800A5FB8") = (EntityCallback)SoarStateInit_BeginFlightMode;
u32 D_800A5FBC asm("D_800A5FBC") = 0xFFFF0000;
EntityCallback D_800A5FC0 asm("D_800A5FC0") = (EntityCallback)RunnEntityDamageEffect;
u32 D_800A5FC4 asm("D_800A5FC4") = 0xFFFF0000;
EntityCallback D_800A5FC8 asm("D_800A5FC8") = (EntityCallback)PlatformStateInit_IdleNoGravity;
u32 D_800A5FCC asm("D_800A5FCC") = 0xFFFF0000;
EntityCallback D_800A5FD0 asm("D_800A5FD0") = (EntityCallback)RunnState_DeathAdvanceLevel;
u32 D_800A5FD4 asm("D_800A5FD4") = 0xFFFF0000;
EntityCallback D_800A5FD8 asm("D_800A5FD8") = (EntityCallback)PlatformStateInit_BounceWithGravity;
u32 D_800A5FDC asm("D_800A5FDC") = 0xFFFF0000;
EntityCallback D_800A5FE0 asm("D_800A5FE0") = (EntityCallback)PlatformStateInit_LandFromFlight;
u32 D_800A5FE4 asm("D_800A5FE4") = 0xFFFF0000;
EntityCallback D_800A5FE8 asm("D_800A5FE8") = (EntityCallback)PlatformState_StopSound;
u32 D_800A5FEC asm("D_800A5FEC") = 0xFFFF0000;
EntityCallback D_800A5FF0 asm("D_800A5FF0") = (EntityCallback)PlatformState_EnablePlayerInput;

/* .data 0x8009CABC..0x8009CADC: Soar's sprite list. */
u32 D_8009CABC[8] asm("D_8009CABC") = {
    SPR_KLAY_DRIVEY_RUN_NORMAL, 0x1E181D10, SPR_KLAY_DRIVEY_JUMP_NORMAL, SPR_KLAY_ENTER_LEVEL,
    SPR_KLAY_DRIVEY_RUN_START, 0x5238CD10, 0x04835000, 0x00000000,
};
