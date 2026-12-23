#include "common.h"
#include "Game/entity.h"

extern void StartAnimSequence13Frames();
extern void StartAnimSequence7Frames();
extern void FlyingBirdState_Fly();
extern void FlyingBirdState_Turn();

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

INCLUDE_ASM("build/cxx", InitFloatingPlatformEntity); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", CollectibleScaledTickCallback); /* src/cxx/breakables.cc */

INCLUDE_ASM("build/cxx", EntityEventHandlerWalkWithTimer); /* src/cxx/platforms_basics.cc */

/* Two-probe ground snap: after applying the animation's position offsets,
 * sample the tile just above (worldY-7) and just below (worldY+2) the entity.
 * The first probe that reports a solid ground tile (nonzero, < 0x3C) settles
 * the entity's worldY onto that tile's slope height. */
INCLUDE_ASM("build/cxx", EntityGroundSnapMovementCallback); /* src/cxx/platforms_basics.cc */

INCLUDE_ASM("build/cxx", SmallBirdState_Idle); /* src/cxx/platforms_basics.cc */

INCLUDE_ASM("build/cxx", SmallBirdState_Turn); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", SmallBirdState_RunDelay1); /* src/cxx/platforms_basics.cc */

INCLUDE_ASM("build/cxx", SmallBirdState_RunDelay2); /* src/cxx/platforms_basics.cc */

INCLUDE_ASM("build/cxx", SmallBirdState_RunDelay3); /* src/cxx/platforms_basics.cc */

/* Small-bird state: run (SQ_SMALL_BIRD_RUN_01), snapping to the ground. */
INCLUDE_ASM("build/cxx", SmallBirdState_Run); /* src/cxx/platforms_basics.cc */

INCLUDE_ASM("build/cxx", StartAnimSequence7Frames); /* src/cxx/platforms_basics.cc */

INCLUDE_ASM("build/cxx", StartAnimSequence13Frames); /* src/cxx/platforms_basics.cc */

INCLUDE_ASM("build/cxx", InitFlyingBird); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", SoundEntityDestroyCallback); /* src/cxx/platforms_basics.cc */

INCLUDE_ASM("build/cxx", FinnModeCollectibleTickCallback); /* src/cxx/platforms_basics.cc */

INCLUDE_ASM("build/cxx", EnemyPathFollowWithFacingFlip); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", FlyingBirdState_Fly); /* src/cxx/platforms_basics.cc */

INCLUDE_ASM("build/cxx", FlyingBirdState_Turn); /* src/cxx/platforms_basics.cc */

INCLUDE_ASM("build/cxx", EnemyDestroyCallback_0x80011228); /* src/cxx/platforms_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80011228); /* src/cxx/platforms_basics.cc */

INCLUDE_ASM("build/cxx", NopStub_80046ce4); /* src/cxx/platforms_basics.cc */

INCLUDE_ASM("build/cxx", NopStub_80046cec); /* src/cxx/platforms_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestroyCallback_Vt80011248); /* src/cxx/platforms_basics.cc */

INCLUDE_ASM("build/cxx", FreeEntityNoTeardown_80046d28); /* src/cxx/platforms_basics.cc */
u32 D_800A5B30[2] asm("D_800A5B30") = {0x32444E45, 0x00000000};
u32 D_800A5B38 asm("D_800A5B38") = 0xFFFF0000;
EntityCallback D_800A5B3C asm("D_800A5B3C") = (EntityCallback)StartAnimSequence13Frames;
u32 D_800A5B40 asm("D_800A5B40") = 0xFFFF0000;
EntityCallback D_800A5B44 asm("D_800A5B44") = (EntityCallback)StartAnimSequence7Frames;
u32 D_800A5B48 asm("D_800A5B48") = 0xFFFF0000;
EntityCallback D_800A5B4C asm("D_800A5B4C") = (EntityCallback)FlyingBirdState_Fly;
u32 D_800A5B50 asm("D_800A5B50") = 0xFFFF0000;
EntityCallback D_800A5B54 asm("D_800A5B54") = (EntityCallback)FlyingBirdState_Turn;
