#include "common.h"
#include "Game/entity.h"

/* -----------------------------------------------------------------------------
 * Local helpers for the FSM callback-slot install/clear pattern.
 *
 * The engine stores each callback as an 8-byte {markerLo, markerHi, fn} slot
 * scattered through the Entity struct (see include/Game/callback_slot.h).
 * cc1 2.7.2 -O2 emits the install/copy sequence cleanly when the slot is
 * built on the stack and assigned through a scratch local — these macros
 * wrap that boilerplate.
 *
 * Preferred matching idiom (see docs/compiler-quirks.md Quirk 6k):
 *   PaddedSlotPair slot;        (* or PadSlot for the 0x28-frame variant *)
 *   s16  m1;
 *   void (*fn)();
 *   ... preamble (callees, vtable, sprite-table stores) ...
 *   do {} while (0);   // @hack BB boundary - pins scheduler
 *   fn = MyTickFn;     // fn-first vs m1-first is per-function; check fdiff
 *   m1 = -1;
 *   SLOT_STORE(slot.s[0], e->tickMarker,  m1, fn);
 *   fn = MyEventFn;
 *   SLOT_STORE(slot.s[0], e->eventMarker, m1, fn);
 *
 * `do {} while (0);` is a zero-instruction basic-block boundary that cc1's
 * sched1 obeys — it replaces the older `__asm__ volatile("" ::: "memory");`
 * + per-fn `__asm__ volatile("" : "=r"(fn) : "0"(fn));` armor for nearly
 * all multi-slot installers. The named `m1`/`fn` locals still drive register
 * coloring (Quirk 6b: fn -> $v1, -1 -> $v0).
 *
 * Single-slot tail installers (e.g. FlyingBirdState_Fly) need TWO boundaries:
 * one before `fn = ...;` (pins `sw ra`) and one between `fn` and the slot
 * stores (pins fn coloring).
 *
 * Cases still using the explicit `__asm__ volatile` fn-barrier:
 *   - rand-conditional fn pointers (JumpMonkeyState_Jump, etc.)
 *   - register-asm sprite-id patterns (EatMonkeyState_Run)
 *   - pointer-coalesce barriers (Quirk 6i, e.g. InitScrollingLayerEntity)
 * -------------------------------------------------------------------------- */

/* The port takes the PSX argument register as a packed word. */

/* Both receivers use the event slot at +8. Unlike GS_NOTIFY_DISPATCH,
 * an empty slot skips just this notification, not the rest of removal. */

INCLUDE_ASM("build/cxx", InitTextBoxEntity); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", DestroyEntityWithChildRemoval); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", TextBoxTickCallback); /* src/cxx/bobbing.cc */

INCLUDE_ASM("build/cxx", InitFireBall); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityTimedStateSwitchTick); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityUpdateWithCollisionOffscreen); /* src/cxx/objects_ticks.cc */

/* Offscreen cull: if this entity AND its linked child (+0x100) are both
 * offscreen, clear the child's active bit (+0x16 bit 0), detach it, and
 * notify the GameState event FSM with EVT_GAME_NOTIFY (3, arg 0, srcEntity=e).
 * First of a five-member family differing only in which linked slot is
 * culled (+0x100/+0x104/+0x108) and an optional trailing tick. */
INCLUDE_ASM("build/cxx", CheckAndDisableChildEntityOffscreen); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", InitScaledPlatformEntity); /* src/cxx/objects.cc */

INCLUDE_ASM("build/cxx", EntityConditionalActivateTick); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityUpdateWithSpawnDataCheck); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityUpdateWithCollisionSpawnCheck); /* src/cxx/objects_ticks.cc */

/* Sibling of CheckAndDisableChildEntityOffscreen for the +0x108 slot. */
INCLUDE_ASM("build/cxx", CheckAndDisableSpawnDataOffscreen); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntitySimpleEventPassthrough_V2); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityEventTimerCountdownWithGameState); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityHideAndDisable); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityShowAndActivate); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", InitEntityWithTypeBasedTimer); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", InitPlatformEntityState); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", InitDirectionalScaledEntity); /* src/cxx/objects.cc */

INCLUDE_ASM("build/cxx", PlatformTimerTickCallback); /* src/cxx/objects.cc */

INCLUDE_ASM("build/cxx", PlatformCollisionTickCallback); /* src/cxx/objects_ticks.cc */

/* Sibling of CheckAndDisableChildEntityOffscreen for the +0x104 slot. */
INCLUDE_ASM("build/cxx", CheckAndDisableSpawnRefOffscreen); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", PlatformEventHandlerSpawnEffect); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", PlatformHideAndDisable); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", PlatformShowAndActivate); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", InitBounceableClayEntity); /* src/cxx/objects_made.cc */

/* Byte-identical duplicate of CheckAndDisableChildEntityOffscreen (the
 * original binary compiled the same code twice). */
INCLUDE_ASM("build/cxx", EntityOffScreenChildCleanup); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityTick_CollisionWithCleanup); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", HazardTimerTickCallback); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", HazardEventHandler_0x1001); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", HazardEventHandler_0x1001_V2); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityEventPassthrough_Event2); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityPathMovementUpdate); /* src/cxx/objects_ticks.cc */

/* Returns the BounceClay enemy to idle: re-installs
 * EntityTick_CollisionWithCleanup on the +0x00 tick slot and
 * HazardEventHandler_0x1001 on the +0x08 event slot, then switches the
 * sprite to 0xF175320E (idle animation). Called after a bounce settles. */
INCLUDE_ASM("build/cxx", BounceClay_IdleState); /* src/cxx/objects_ticks.cc */

/* Destroying state for a bounce-clay hazard: arms the +0x110 timer, installs
 * the hazard timer tick + event passthrough, swaps to the destroying sprite,
 * and queues BounceClay_HiddenState as the next state. */

INCLUDE_ASM("build/cxx", BounceClay_DestroyingState); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", HazardActiveState); /* src/cxx/objects_made.cc */

/* Hidden state for a bounce-clay hazard: clears the event slot, installs the
 * hazard timer tick, sets the hidden sprite + blank anim, drops render flags,
 * and clears the child sprite-context active byte. */
INCLUDE_ASM("build/cxx", BounceClay_HiddenState); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", InitFireWall); /* src/cxx/objects.cc */

INCLUDE_ASM("build/cxx", TimedEntityTickCallback); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", TimedEntityTickCallbackWithCollision); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityUpdateWithCollisionWrapper); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", SwitchEventHandler_SetGameFlag); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityIncrementWorldX); /* src/cxx/objects_ticks.cc */

/* Hides an entity for 0x1E ticks: arms the byte timer at +0x104, clears the
 * child sub-entity's active byte (+0x34 -> +0xA), drops render flags, then
 * installs the timed-tick callback, clears the event slot, and queues
 * InitSwitchActivatedState to fire when the timer elapses. */
INCLUDE_ASM("build/cxx", EntityHideWithTimer); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", InitSwitchActivatedState); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", InitSwitchMovingState); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", InitSwitchBlockEntity); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", TrackerEntityTickCallback); /* src/cxx/objects.cc */

INCLUDE_ASM("build/cxx", EntityEventHandler_SetFlag0x110); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", InitEnemySpawnerEntity); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", SpawnerEntityTickCallback); /* src/cxx/drifters.cc */

INCLUDE_ASM("build/cxx", InitTriggerZoneEntity); /* src/cxx/teleporter.cc */

INCLUDE_ASM("build/cxx", TeleporterTickCallback); /* src/cxx/objects.cc */

INCLUDE_ASM("build/cxx", TeleporterActivateTickCallback); /* src/cxx/teleport_out.cc */

INCLUDE_ASM("build/cxx", TeleporterEventPassthrough_Event2); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", TeleporterActivate); /* src/cxx/objects.cc */

INCLUDE_ASM("build/cxx", InitTeleporterActivatingState); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", CreateCameraEntity); /* src/cxx/objects.cc */

INCLUDE_ASM("build/cxx", TeleporterTransitionTickCallback); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", TeleporterPortalEventHandler); /* src/cxx/portal.cc */

/* Teleporter "exit/settle" state: if a linked entity (+0x108) exists, hides its
 * sprite context (active byte +0xA = 0); restores the entity's render scale
 * (0x50/0x54) from the saved value at +0x104; installs the plain update tick +
 * the portal event handler on the tick/event slots; swaps to the exit sprite
 * (0x1A2AB594) and clears the render flags. */
INCLUDE_ASM("build/cxx", TeleporterExitState); /* src/cxx/objects.cc */

INCLUDE_ASM("build/cxx", InitIndexedSpriteEntity); /* src/cxx/objects_made.cc */

/* CheckAndDisableChildEntityOffscreen + unconditional EntityUpdateCallback
 * tick afterwards (per-frame parent cleanup wrapper). */
INCLUDE_ASM("build/cxx", EntityOffscreenParentCleanupTick); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", InitCameraTrackingEntity); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", SoundEmitterDestroyCallback); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", SoundEmitterWithPanningTick); /* src/cxx/objects.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80011068); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80011088); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt800110A8); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt800111C8); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt800110E8); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80011108); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80011128); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80011148); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80011168); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80011188); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", NopStub_80045e70); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", NopStub_80045e78); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt800111C8_80045e80); /* src/cxx/objects_ticks.cc */

INCLUDE_ASM("build/cxx", FreeEntityNoTeardown_80045eb4); /* src/cxx/objects_ticks.cc */
extern void EntityHideAndDisable();
extern void PlatformHideAndDisable();
extern void BounceClay_IdleState();
extern void BounceClay_DestroyingState();
extern void EntityHideWithTimer();
extern void EntityShowAndActivate();
extern void PlatformShowAndActivate();
extern void HazardActiveState();
extern void TeleporterActivate();
extern void TeleporterExitState();
u32 D_800A5AD8[2] asm("D_800A5AD8") = {0x32444E45, 0x00000000};
u32 D_800A5AE0 asm("D_800A5AE0") = 0xFFFF0000;
EntityCallback D_800A5AE4 asm("D_800A5AE4") = (EntityCallback)EntityHideAndDisable;
u32 PLATFORM_ACTIVATE_BY_FRAME_STATE_MARKER asm("D_800A5AE8") = 0xFFFF0000;
EntityCallback PLATFORM_ACTIVATE_BY_FRAME_STATE_CALLBACK asm("D_800A5AEC") = (EntityCallback)EntityShowAndActivate;
u32 D_800A5AF0 asm("D_800A5AF0") = 0xFFFF0000;
EntityCallback D_800A5AF4 asm("D_800A5AF4") = (EntityCallback)PlatformShowAndActivate;
u32 D_800A5AF8 asm("D_800A5AF8") = 0xFFFF0000;
EntityCallback D_800A5AFC asm("D_800A5AFC") = (EntityCallback)PlatformHideAndDisable;
u32 D_800A5B00 asm("D_800A5B00") = 0xFFFF0000;
EntityCallback D_800A5B04 asm("D_800A5B04") = (EntityCallback)BounceClay_IdleState;
u32 HAZARD_TIMER_EXPIRED_STATE_MARKER asm("D_800A5B08") = 0xFFFF0000;
EntityCallback HAZARD_TIMER_EXPIRED_STATE_CALLBACK asm("D_800A5B0C") = (EntityCallback)HazardActiveState;
u32 HAZARD_READY_STATE_MARKER asm("D_800A5B10") = 0xFFFF0000;
EntityCallback HAZARD_READY_STATE_CALLBACK asm("D_800A5B14") = (EntityCallback)BounceClay_DestroyingState;
u32 D_800A5B18 asm("D_800A5B18") = 0xFFFF0000;
EntityCallback D_800A5B1C asm("D_800A5B1C") = (EntityCallback)EntityHideWithTimer;
u32 D_800A5B20 asm("D_800A5B20") = 0xFFFF0000;
EntityCallback D_800A5B24 asm("D_800A5B24") = (EntityCallback)TeleporterActivate;
u32 D_800A5B28 asm("D_800A5B28") = 0xFFFF0000;
EntityCallback D_800A5B2C asm("D_800A5B2C") = (EntityCallback)TeleporterExitState;
