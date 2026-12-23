#include "common.h"
#include "Game/entity.h"

extern void ClayballIndicatorState_Wait();
extern void ClayballState_DestroyWithDebris();
extern void ShrineyGuardDeactivateWithSound();
extern void ClayballState_HideIndicatorAndWait();

INCLUDE_ASM("build/cxx", CalculatePathDistance); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", UpdateEntityAlongPath); /* src/cxx/path.cc */

INCLUDE_ASM("build/cxx", InterpolateTimedPathPosition); /* src/cxx/path_walk.cc */

INCLUDE_ASM("build/cxx", InitGenericSpriteEntity); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", InitClayballProjectile); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", GenericSpriteEntityInitCallback); /* src/cxx/way_sign.cc */

/* If the entity has a spawn record (+0x100), test its (x,y) @ +0x8/+0xA
 * against the level's trigger zones; on a hit whose attribute resolves to an
 * RGB tint, stamp the r/g/b into the render context (+0x34) at +0x34..+0x36. */
INCLUDE_ASM("build/cxx", EntityCheckTriggerZone); /* src/cxx/clayball_basics.cc */

INCLUDE_ASM("build/cxx", GenericSpriteEntityTickCallback); /* src/cxx/scenery.cc */

INCLUDE_ASM("build/cxx", EntityCollision_SpawnSwitchBlock); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", EntityTick_InterpolateTimedPath); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", InitClockPlatformWithTimer); /* src/cxx/clock_platform.cc */

INCLUDE_ASM("build/cxx", EntityDestructor_WithChildEntityCleanup); /* src/cxx/clayball_child.cc */

INCLUDE_ASM("build/cxx", ClayballIndicatorWaitTick); /* src/cxx/clayball_basics.cc */

INCLUDE_ASM("build/cxx", ClayballIndicatorExpandTick); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", ClayballIndicatorTimerTick); /* src/cxx/clayball_basics.cc */

INCLUDE_ASM("build/cxx", ClayballIndicatorEventHandler); /* src/cxx/sign_platform.cc */

INCLUDE_ASM("build/cxx", ClayballState_HideIndicatorAndWait); /* src/cxx/clayball_basics.cc */

INCLUDE_ASM("build/cxx", ClayballState_DestroyWithDebris); /* src/cxx/clay_marker.cc */

INCLUDE_ASM("build/cxx", ClayballIndicatorState_Wait); /* src/cxx/clayball_basics.cc */

INCLUDE_ASM("build/cxx", ShrineyGuardDeactivateWithSound); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", UpdateChildEntityOffset); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", InitClayballOnPath); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", PathFollowerEventHandler); /* src/cxx/sign_platform.cc */

INCLUDE_ASM("build/cxx", PathFollowerUpdatePosition); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", PathFollowerUpdateWithSpeedDown); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", PathFollowerUpdateWithSpeedUp); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", InitClayballAtWaypoint); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", PathFollowerTickWithCollision); /* src/cxx/clayball_basics.cc */

INCLUDE_ASM("build/cxx", PathFollowerTickWithOffscreenCheck); /* src/cxx/platforms_made.cc */

INCLUDE_ASM("build/cxx", PathFollowerApplyFallVelocity); /* src/cxx/clayball_basics.cc */

INCLUDE_ASM("build/cxx", ShrineyGuardEventHandler); /* src/cxx/sign_platform.cc */
u32 D_800A5CE0[2] asm("D_800A5CE0") = {0x32444E45, 0x00000000};
u32 D_800A5CE8 asm("D_800A5CE8") = 0xFFFF0000;
EntityCallback D_800A5CEC asm("D_800A5CEC") = (EntityCallback)ClayballIndicatorState_Wait;
u32 D_800A5CF0 asm("D_800A5CF0") = 0xFFFF0000;
EntityCallback D_800A5CF4 asm("D_800A5CF4") = (EntityCallback)ClayballState_DestroyWithDebris;
u32 D_800A5CF8 asm("D_800A5CF8") = 0xFFFF0000;
EntityCallback D_800A5CFC asm("D_800A5CFC") = (EntityCallback)ShrineyGuardDeactivateWithSound;
u32 D_800A5D00 asm("D_800A5D00") = 0xFFFF0000;
EntityCallback D_800A5D04 asm("D_800A5D04") = (EntityCallback)ClayballState_HideIndicatorAndWait;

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

/* Constructor for the switch-triggered clayball variants (entity types
 * 090/091/092): sets up sprite 0x3C0, temporarily swaps the collision
 * vtable to CLAYBALL_TEARDOWN_VTABLE for GenericSpriteEntityInitCallback, restores the
 * gameplay vtable SWITCH_CLAYBALL_GAMEPLAY_VTABLE, clears live state (+0x11A,+0x124) and calls
 * ClayballResetState to drop any leftover linked switch-block. */
INCLUDE_ASM("build/cxx", InitClayballWithSwitchBlock); /* src/cxx/clayball_basics.cc */

/* Event handler for the switch-triggered clayball: routes a small set of
 * messages — 1004 ("switch-block attached", store sender ptr at 0x124),
 * 1005 ("switch-block detached", clear 0x124), 100B (no-op pass-through),
 * 1015 ("player signal": if def signal id at +0x15 matches, ClayballResetState).
 * @ 80058AAC — switch case layout diff; cc1 puts stores in j delay slots,
 * GCC doesn't reproduce. */
INCLUDE_ASM("build/cxx", ClayballSwitchEventHandler); /* src/cxx/platforms_made.cc */

/* Signal listener for the on-demand clayball spawn: when global event
 * 0x1014 arrives carrying the def's signal id (def[0x15]), record the
 * caller's payload at +0x128 and trigger ClayballSpawnSwitchBlock — i.e.
 * the clayball remains dormant until its named trigger fires. */
INCLUDE_ASM("build/cxx", ClayballSpawnOnSignalHandler); /* src/cxx/clayball_basics.cc */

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

/* Destructor for the sound-emitting clayball: silences the two managed
 * SPU voices (rolling loop at +0x128, impact/short loop at +0x12C),
 * marks both voice handles as -1, swaps back to the teardown vtable,
 * runs the generic destroy, and frees from the BLB heap when requested. */
INCLUDE_ASM("build/cxx", ShrineyGuardDestroyWithSoundCleanup); /* src/cxx/clayball_basics.cc */

/* Generic destructor for the clayball entity family: restores the
 * teardown vtable (CLAYBALL_TEARDOWN_VTABLE), runs DestroyEntityAndFreeMemory, and
 * releases the entity back to the BLB heap when bit 0 of flags is set.
 * The next five copies are byte-identical duplicates of this body — the
 * compiler emitted one per clayball-variant init site because each one
 * referenced this destructor as a separate static callback. */
INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt800116E8); /* src/cxx/clayball_basics.cc */

/* Duplicate of EntityDestroyCallback_Vt800116E8 (clayball-variant copy). */
INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt800116E8_800594a0); /* src/cxx/clayball_basics.cc */

/* Duplicate of EntityDestroyCallback_Vt800116E8 (clayball-variant copy). */
INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt800116E8_80059504); /* src/cxx/clayball_basics.cc */

/* Duplicate of EntityDestroyCallback_Vt800116E8 (clayball-variant copy). */
INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt800116E8_80059568); /* src/cxx/clayball_basics.cc */

/* Duplicate of EntityDestroyCallback_Vt800116E8 (clayball-variant copy). */
INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt800116E8_800595cc); /* src/cxx/clayball_basics.cc */

/* No-op callback used as a null/placeholder slot in a clayball vtable
 * (e.g. an unused movement or pre-tick hook). */
INCLUDE_ASM("build/cxx", func_80059630); /* src/cxx/clayball_basics.cc */

/* No-op callback used as a null/placeholder slot in a clayball vtable
 * (paired with func_80059630 — likely the matching event/post-tick stub). */
INCLUDE_ASM("build/cxx", func_80059638); /* src/cxx/clayball_basics.cc */

/* Lightweight destructor variant used by the simpler 0x1C-byte clayball
 * helper entity: swaps in the small-clayball-helper vtable (D_80011708)
 * and conditionally frees via the no-teardown path. */
INCLUDE_ASM("build/cxx", EntityDestroy_SmallClayballHelper); /* src/cxx/clayball_basics.cc */

/* Bare heap release used by EntityDestroy_SmallClayballHelper — frees `entity`
 * from g_pBlbHeapBase without running any per-field teardown. The `size`
 * parameter is accepted but ignored (caller passes 0x1C). */
INCLUDE_ASM("build/cxx", FreeEntityNoTeardown_80059674); /* src/cxx/clayball_basics.cc */
