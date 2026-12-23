#include "common.h"
#include "Game/anim_frame_events.h"
#include "Game/asset_ids.h"
#include "functions.h"
#include "Game/callback_slot.h"
#include "Game/fsm_dispatch.h"
#include "Game/boss_entities.h"
#include "Game/spracc_records.h"
#include "globals.h"
#include "Game/entity_events.h"
#include "Game/clayball_entities.h"
extern void EntitySetState(Entity *e, u32 marker, EntityCallback fn);
extern void MonkeyMageState_Idle(Entity *e);
extern void SetAnimationTargetFrameIndex(Entity *e, s32 id);

extern void ApplyAnimationPositionOffsets();
extern void BadDogState_Idle();

extern void JoeHeadJoeState_HideAndNotifyGameState();

extern s32 CollisionCheckWrapper(Entity *e, s32 a1, s32 a2, s32 a3);

extern void JoeHeadJoeState_IdleAfterCollision();

INCLUDE_ASM("build/cxx", CalculatePathDistance); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", UpdateEntityAlongPath); /* src/cxx/path.cc */

INCLUDE_ASM("build/cxx", InterpolateTimedPathPosition); /* src/cxx/path_walk.cc */

INCLUDE_ASM("build/cxx", InitGenericSpriteEntity); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", InitClayballProjectile); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", GenericSpriteEntityInitCallback); /* src/cxx/way_sign.cc */

extern s32 CheckTriggerZoneCollision(GameState *gs, s16 x, s16 y, s32 *outAttr, s32 *outData);
extern s32 HandleGenericTriggerZone(s32 unused, u8 zoneId, u8 *outR, u8 *outG, u8 *outB);

/* If the entity has a spawn record (+0x100), test its (x,y) @ +0x8/+0xA
 * against the level's trigger zones; on a hit whose attribute resolves to an
 * RGB tint, stamp the r/g/b into the render context (+0x34) at +0x34..+0x36. */
void EntityCheckTriggerZone(u8 *e) {
    u8 *spawnRec = *(u8 **)(e + 0x100);
    s32 attr, data;
    u8 r, g, b;
    u8 *ctx;

    if (spawnRec == NULL) {
        return;
    }
    if ((CheckTriggerZoneCollision(g_pGameState, *(s16 *)(spawnRec + 0x8),
                                   *(s16 *)(spawnRec + 0xA), &attr, &data) & 0xFF) == 0) {
        return;
    }
    if ((HandleGenericTriggerZone((s32)g_pGameState, (u8)attr, &r, &g, &b) & 0xFF) == 0) {
        return;
    }
    ctx = *(u8 **)(e + 0x34);
    {
        /* copy to non-addressable temps so all three loads hoist above the
         * stores (r/g/b are address-taken and would otherwise alias ctx) */
        u8 rr = r, gg = g, bb = b;
        ctx[0x34] = rr;
        ctx[0x35] = gg;
        ctx[0x36] = bb;
    }
}

INCLUDE_ASM("build/cxx", GenericSpriteEntityTickCallback); /* src/cxx/scenery.cc */

INCLUDE_ASM("build/cxx", EntityCollision_SpawnSwitchBlock); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", EntityTick_InterpolateTimedPath); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", InitClockPlatformWithTimer); /* src/cxx/clock_platform.cc */

INCLUDE_ASM("build/cxx", EntityDestructor_WithChildEntityCleanup); /* src/cxx/clayball_child.cc */

extern u32 D_800A5CF0 asm("D_800A5CF0");
extern EntityCallback D_800A5CF4 asm("D_800A5CF4");
extern void GenericSpriteEntityTickCallback(Entity *e);
extern void UpdateChildEntityOffset(Entity *e);
void ClayballIndicatorWaitTick(u8 *e) {
    u8 t = e[0x124];
    if (t != 0) {
        t = t - 1;
        e[0x124] = t;
        if ((t & 0xFF) == 0) {
            EntitySetState((Entity *)e, D_800A5CF0, D_800A5CF4);
        }
    }
    GenericSpriteEntityTickCallback((Entity *)e);
    UpdateChildEntityOffset((Entity *)e);
}

INCLUDE_ASM("build/cxx", ClayballIndicatorExpandTick); /* src/cxx/platforms_made.cc */

extern u32 D_800A5CF8 asm("D_800A5CF8");
extern EntityCallback D_800A5CFC asm("D_800A5CFC");
void ClayballIndicatorTimerTick(u8 *e) {
    u16 t = *(u16 *)(e + 0x134);
    if (t != 0) {
        t = t - 1;
        *(u16 *)(e + 0x134) = t;
        if ((t & 0xFFFF) == 0) {
            EntitySetState((Entity *)e, D_800A5CF8, D_800A5CFC);
        }
    }
    EntityUpdateCallback((Entity *)e);
}

INCLUDE_ASM("build/cxx", ClayballIndicatorEventHandler); /* src/cxx/sign_platform.cc */

extern void ClayballIndicatorWaitTick();
extern void ClayballIndicatorEventHandler();

void ClayballState_HideIndicatorAndWait(u8 *e) {
    PadSlot slot;
    s16 m1;
    register void (*fn)() PSX_REG("$3");
    e[0x124] = 0x1E;
    SetAnimationTargetFrameIndex((Entity *)*(void **)(e + 0x130), -1);
    fn = (void (*)())ClayballIndicatorWaitTick;
    __asm__ __volatile__("" : : "r"(fn));
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x00) = slot.s;
    fn = (void (*)())ClayballIndicatorEventHandler;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x08) = slot.s;
}

INCLUDE_ASM("build/cxx", ClayballState_DestroyWithDebris); /* src/cxx/clay_marker.cc */

void ClayballIndicatorState_Wait(u8 *e) {
    PadSlot slot;
    s16 m1;
    register void (*fn)() PSX_REG("$3");
    fn = (void (*)())ClayballIndicatorWaitTick;
    __asm__ __volatile__("" : : "r"(fn));
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x00) = slot.s;
    fn = (void (*)())ClayballIndicatorEventHandler;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x08) = slot.s;
}

INCLUDE_ASM("build/cxx", ShrineyGuardDeactivateWithSound); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", UpdateChildEntityOffset); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", InitClayballOnPath); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", PathFollowerEventHandler); /* src/cxx/sign_platform.cc */

INCLUDE_ASM("build/cxx", PathFollowerUpdatePosition); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", PathFollowerUpdateWithSpeedDown); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", PathFollowerUpdateWithSpeedUp); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", InitClayballAtWaypoint); /* src/cxx/platforms_made.cc */

void PathFollowerTickWithCollision(u8 *e) {
    EntityUpdateCallback((Entity *)e);
    if (e[0x111] != 0) {
        CollisionCheckWrapper((Entity *)e, 2, 0x1007, *(s32 *)(e + 0x114));
    }
}

INCLUDE_ASM("build/cxx", PathFollowerTickWithOffscreenCheck); /* src/cxx/platforms_made.cc */

void PathFollowerApplyFallVelocity(u8 *e) {
    *(u16 *)(e + 0x6A) = *(u16 *)(e + 0x6A) + *(u16 *)(e + 0x128);
    *(u16 *)(e + 0x128) = *(u16 *)(e + 0x128) + 1;
}

INCLUDE_ASM("build/cxx", ShrineyGuardEventHandler); /* src/cxx/sign_platform.cc */
extern void MonkeyMageState_Idle();
extern void ClayballIndicatorState_Wait();
extern void ClayballState_DestroyWithDebris();
extern void ShrineyGuardDeactivateWithSound();
extern void ClayballState_HideIndicatorAndWait();
u32 D_800A5CE0[2] asm("D_800A5CE0") = {0x32444E45, 0x00000000};
u32 D_800A5CE8 asm("D_800A5CE8") = 0xFFFF0000;
EntityCallback D_800A5CEC asm("D_800A5CEC") = (EntityCallback)ClayballIndicatorState_Wait;
u32 D_800A5CF0 asm("D_800A5CF0") = 0xFFFF0000;
EntityCallback D_800A5CF4 asm("D_800A5CF4") = (EntityCallback)ClayballState_DestroyWithDebris;
u32 D_800A5CF8 asm("D_800A5CF8") = 0xFFFF0000;
EntityCallback D_800A5CFC asm("D_800A5CFC") = (EntityCallback)ShrineyGuardDeactivateWithSound;
u32 D_800A5D00 asm("D_800A5D00") = 0xFFFF0000;
EntityCallback D_800A5D04 asm("D_800A5D04") = (EntityCallback)ClayballState_HideIndicatorAndWait;

extern u8 CLAYBALL_TEARDOWN_VTABLE[] asm("D_800116E8");
extern u8 SMALL_CLAYBALL_HELPER_VTABLE[] asm("D_80011708");

/* Per-tick path update for the looping clayball/circular-platform entity:
 * advances a timed path via InterpolateTimedPathPosition, writes the
 * resulting screen pos into the entity, and on the final waypoint zeroes
 * velocity, swaps in the PathFollower fall callbacks, and forwards event
 * 0x1006 ("path complete") to the linked switch-block at 0x124. */
INCLUDE_ASM("build/cxx", CircularPlatformUpdatePath); /* src/cxx/platforms_made.cc */

/* Constructor for the circular-platform / looping-clayball entity variant
 * (sprite 0x3C0): installs ClayballTickWithParticleSpawn as tick,
 * CircularPlatformEventHandler as event handler, and
 * CircularPlatformUpdateWithMirror as movement callback. */
INCLUDE_ASM("build/cxx", InitCircularPlatformEntity); /* src/cxx/platforms_made.cc */

/* Standard clayball per-tick callback: runs the sprite/animation tick,
 * then (if the "active" byte at +0x122 is set) dispatches a damage event
 * (code 3) to each player in the active list and spawns a trailing dust
 * particle (effect id 0x108) ~0x22 px below the ball — the rolling FX. */
INCLUDE_ASM("build/cxx", ClayballTickWithParticleSpawn); /* src/cxx/platforms_made.cc */

/* Event handler for the circular-platform clayball: on the per-frame
 * "tick" event (1 / 0x100B) and once the linked switch (0x11C) is unset,
 * resolves spawn coords via SetEntitySpawnData and lazily creates the
 * paired SwitchBlock (event 0x114 = allocate-switch). */
INCLUDE_ASM("build/cxx", CircularPlatformEventHandler); /* src/cxx/sign_platform.cc */

/* Movement callback wrapping InterpolateTimedPathPosition with an optional
 * X-axis mirror (negate sample.x when mirror flag at +0x12C ∈ {0..2}),
 * so the path can be reused for left/right-facing platforms.
 * @ 8005894C — arg ordering and s16 arithmetic diffs vs cc1. */
INCLUDE_ASM("build/cxx", CircularPlatformUpdateWithMirror); /* src/cxx/platforms_made.cc */

extern SpriteEntity *InitEntitySprite(SpriteEntity *entity, u8 *def, s32 spriteId, s16 x, s16 y, s32 unused);
extern void GenericSpriteEntityInitCallback(SpriteEntity *entity, u16 param, u8 flags, s32 zero);
extern void ClayballResetState(SwitchClayballEntity *entity);
extern u8 SWITCH_CLAYBALL_GAMEPLAY_VTABLE[] asm("D_80011648");

/* Constructor for the switch-triggered clayball variants (entity types
 * 090/091/092): sets up sprite 0x3C0, temporarily swaps the collision
 * vtable to CLAYBALL_TEARDOWN_VTABLE for GenericSpriteEntityInitCallback, restores the
 * gameplay vtable SWITCH_CLAYBALL_GAMEPLAY_VTABLE, clears live state (+0x11A,+0x124) and calls
 * ClayballResetState to drop any leftover linked switch-block. */
SwitchClayballEntity *InitClayballWithSwitchBlock(SwitchClayballEntity *entity, u8 *def, u8 *spawnContext, u8 flags) {
    ClayballSpawnDef *defData = (ClayballSpawnDef *)def;
    InitEntitySprite(&entity->sprite, spawnContext, 0x3C0, defData->worldX, (s16)(defData->worldY - 1), 0);
    entity->sprite.base.collisionVtable = CLAYBALL_TEARDOWN_VTABLE;
    entity->spawnDef = def;
    GenericSpriteEntityInitCallback(&entity->sprite, defData->initParam, flags, 0);
    entity->sprite.base.collisionVtable = SWITCH_CLAYBALL_GAMEPLAY_VTABLE;
    entity->active = 0;
    entity->linkedEntity = NULL;
    ClayballResetState(entity);
    return entity;
}

/* Event handler for the switch-triggered clayball: routes a small set of
 * messages — 1004 ("switch-block attached", store sender ptr at 0x124),
 * 1005 ("switch-block detached", clear 0x124), 100B (no-op pass-through),
 * 1015 ("player signal": if def signal id at +0x15 matches, ClayballResetState).
 * @ 80058AAC — switch case layout diff; cc1 puts stores in j delay slots,
 * GCC doesn't reproduce. */
INCLUDE_ASM("build/cxx", ClayballSwitchEventHandler); /* src/cxx/platforms_made.cc */

extern void ClayballSpawnSwitchBlock(SwitchClayballEntity *entity);

/* Signal listener for the on-demand clayball spawn: when global event
 * 0x1014 arrives carrying the def's signal id (def[0x15]), record the
 * caller's payload at +0x128 and trigger ClayballSpawnSwitchBlock — i.e.
 * the clayball remains dormant until its named trigger fires. */
s32 ClayballSpawnOnSignalHandler(SwitchClayballEntity *entity, u16 event, u32 param, s32 arg3) {
    if (event == EVT_SIGNAL_FIRE) {
        u8 *sub = entity->spawnDef;
        if (param == sub[0x15]) {
            entity->signalPayload = arg3;
            ClayballSpawnSwitchBlock(entity);
        }
    }
    return 0;
}

/* Teardown helper: if a paired switch-block exists at +0x11C remove it
 * from all entity lists and clear the slot, and if a linked follower
 * entity at +0x124 is bound dispatch event 0x1006 ("unbind / detach")
 * to it before zeroing the link. Returns the clayball to a clean state. */
INCLUDE_ASM("build/cxx", ClayballResetState); /* src/cxx/clayball.cc */

/* Allocates and inits the SwitchBlock paired with this clayball, picking
 * one of three sprite ids based on def[0x12] (0x5A/0x5B/default → the
 * three switch-clayball flavours), wires it into the sorted render list,
 * and back-links it to the parent clayball at 0x11C / 0x100. */
INCLUDE_ASM("build/cxx", ClayballSpawnSwitchBlock); /* src/cxx/sign_platform.cc */

/* Constructor for the "bonus" clayball (entity type 093). Despite the
 * name in symbol_addrs, the engine wires it up with the ShrineyGuard
 * sound-emitting callbacks (ShrineyGuardEventWithSound +
 * ShrineyGuardSoundUpdateTick) — so the bonus clayball is the
 * audio-driven rolling variant that uses two SPU voices for its rolling
 * and impact sounds. */
INCLUDE_ASM("build/cxx", InitBonusClayballEntity); /* src/cxx/platforms_made.cc */

/* Per-tick callback for the sound-emitting ("ShrineyGuard") clayball:
 * keeps the 3D pan of the rolling-loop voice at +0x12C in sync with the
 * entity's screen pos, fires a one-shot impact sound on the +0x126 trigger
 * (and pings the player via event 0x1014), decrements the windup counter
 * at +0x124 to cross-fade into a shorter loop, then on expiry stops both
 * voices, plays the end SFX, sends event 0x1015 to the player, and finally
 * runs the generic sprite tick. */
INCLUDE_ASM("build/cxx", ShrineyGuardSoundUpdateTick); /* src/cxx/platforms_made.cc */

/* Event handler twin of CircularPlatformEventHandler for the
 * sound-emitting clayball: same lazy SwitchBlock creation logic on the
 * tick events, just kept separate so the bonus/audio variant can carry
 * its own per-event behaviour without disturbing the platform path. */
INCLUDE_ASM("build/cxx", ShrineyGuardEventWithSound); /* src/cxx/sign_platform.cc */

extern u8 SOUND_CLAYBALL_SHUTDOWN_VTABLE[] asm("D_80011628");
extern void FreeEntityNoTeardown_80059674(Entity *entity, s32 size);

/* Destructor for the sound-emitting clayball: silences the two managed
 * SPU voices (rolling loop at +0x128, impact/short loop at +0x12C),
 * marks both voice handles as -1, swaps back to the teardown vtable,
 * runs the generic destroy, and frees from the BLB heap when requested. */
void ShrineyGuardDestroyWithSoundCleanup(SoundClayballEntity *entity, s32 flags) {
    entity->sprite.base.collisionVtable = SOUND_CLAYBALL_SHUTDOWN_VTABLE;
    StopSPUVoice(entity->rollingVoice);
    entity->rollingVoice = -1;
    StopSPUVoice(entity->impactVoice);
    entity->impactVoice = -1;
    entity->sprite.base.collisionVtable = CLAYBALL_TEARDOWN_VTABLE;
    DestroyEntityAndFreeMemory(&entity->sprite, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

/* Generic destructor for the clayball entity family: restores the
 * teardown vtable (CLAYBALL_TEARDOWN_VTABLE), runs DestroyEntityAndFreeMemory, and
 * releases the entity back to the BLB heap when bit 0 of flags is set.
 * The next five copies are byte-identical duplicates of this body — the
 * compiler emitted one per clayball-variant init site because each one
 * referenced this destructor as a separate static callback. */
void EntityDestroyCallback_Vt800116E8(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = CLAYBALL_TEARDOWN_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

/* Duplicate of EntityDestroyCallback_Vt800116E8 (clayball-variant copy). */
void EntityDestroyCallback_Vt800116E8_800594a0(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = CLAYBALL_TEARDOWN_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

/* Duplicate of EntityDestroyCallback_Vt800116E8 (clayball-variant copy). */
void EntityDestroyCallback_Vt800116E8_80059504(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = CLAYBALL_TEARDOWN_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

/* Duplicate of EntityDestroyCallback_Vt800116E8 (clayball-variant copy). */
void EntityDestroyCallback_Vt800116E8_80059568(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = CLAYBALL_TEARDOWN_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

/* Duplicate of EntityDestroyCallback_Vt800116E8 (clayball-variant copy). */
void EntityDestroyCallback_Vt800116E8_800595cc(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = CLAYBALL_TEARDOWN_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

/* No-op callback used as a null/placeholder slot in a clayball vtable
 * (e.g. an unused movement or pre-tick hook). */
void func_80059630(void) {
}

/* No-op callback used as a null/placeholder slot in a clayball vtable
 * (paired with func_80059630 — likely the matching event/post-tick stub). */
void func_80059638(void) {
}

/* Lightweight destructor variant used by the simpler 0x1C-byte clayball
 * helper entity: swaps in the small-clayball-helper vtable (D_80011708)
 * and conditionally frees via the no-teardown path. */
void EntityDestroy_SmallClayballHelper(Entity *entity, s32 flags) {
    entity->collisionVtable = SMALL_CLAYBALL_HELPER_VTABLE;
    if (flags & 1) {
        FreeEntityNoTeardown_80059674(entity, 0x1C);
    }
}

/* Bare heap release used by EntityDestroy_SmallClayballHelper — frees `entity`
 * from g_pBlbHeapBase without running any per-field teardown. The `size`
 * parameter is accepted but ignored (caller passes 0x1C). */
void FreeEntityNoTeardown_80059674(Entity *entity, s32 size) {
    FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
}
