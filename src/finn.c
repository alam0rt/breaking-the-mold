#include "common.h"
#include "Game/asset_ids.h"
#include "Game/entity.h"

extern void FinnState_Spawn();
extern void FinnSetActiveState();
extern void FinnSetTurnState();
extern void FinnSetInitState();

/*
 * src/cxx/finn.cc holds this file as C++ classes (all but the private base-class
 * copies at the end) and every function matches. The functions still written in
 * C here are the ones the PC port compiles.
 */

INCLUDE_ASM("build/cxx", CreateFinnPlayerEntity); /* src/cxx/finn.cc */

INCLUDE_ASM("build/cxx", FinnDestroyWithSoundCleanup); /* src/cxx/finn_basics.cc */

INCLUDE_ASM("build/cxx", FinnMainTickCallback); /* src/cxx/finn.cc */

INCLUDE_ASM("build/cxx", FINN_CollisionHandler); /* src/cxx/finn.cc */

INCLUDE_ASM("build/cxx", FinnCollisionEventHandler); /* src/cxx/finn.cc */

INCLUDE_ASM("build/cxx", FinnCollisionEventHandler_Alt); /* src/cxx/finn.cc */

INCLUDE_ASM("build/cxx", FinnDamageEventHandler); /* src/cxx/finn.cc */

INCLUDE_ASM("build/cxx", FINN_ApplyHorizontalVelocity); /* src/cxx/finn.cc */

INCLUDE_ASM("build/cxx", FinnStateIdle); /* src/cxx/finn.cc */

INCLUDE_ASM("build/cxx", FinnState_Spawn); /* src/cxx/finn.cc */

/* FinnSetTurnState @ 0x80074C84 - marks the turn, installs the collision
 * handler and turn sprite, and queues FinnState_Spawn. */
INCLUDE_ASM("build/cxx", FinnSetTurnState); /* src/cxx/finn.cc */

INCLUDE_ASM("build/cxx", FinnSetInitState); /* src/cxx/finn.cc */

INCLUDE_ASM("build/cxx", FinnSetActiveState); /* src/cxx/finn.cc */

INCLUDE_ASM("build/cxx", FinnAnimationEndCallback); /* src/cxx/finn.cc */

/* Accessors for the input pointer at +0x100; nothing calls them. */
INCLUDE_ASM("build/cxx", FinnGetInput); /* src/cxx/finn_basics.cc */

INCLUDE_ASM("build/cxx", FinnSetInput); /* src/cxx/finn_basics.cc */

INCLUDE_ASM("build/cxx", NopStub_80074f24); /* src/cxx/finn_basics.cc */

INCLUDE_ASM("build/cxx", NopStub_80074f2c); /* src/cxx/finn_basics.cc */

INCLUDE_ASM("build/cxx", FinnDestroyCallback_Vtable0x80011e34); /* src/cxx/finn_basics.cc */

INCLUDE_ASM("build/cxx", FreeEntityNoTeardown_80074f68); /* src/cxx/finn_basics.cc */
u32 D_800A6014[2] asm("D_800A6014") = {0x32444E45, 0x00000000};
u32 D_800A601C asm("D_800A601C") = 0xFFFF0000;
EntityCallback D_800A6020 asm("D_800A6020") = (EntityCallback)FinnState_Spawn;
u32 D_800A6024 asm("D_800A6024") = 0xFFFF0000;
EntityCallback D_800A6028 asm("D_800A6028") = (EntityCallback)FinnSetActiveState;
u32 D_800A602C asm("D_800A602C") = 0xFFFF0000;
EntityCallback D_800A6030 asm("D_800A6030") = (EntityCallback)FinnSetTurnState;
u32 D_800A6034 asm("D_800A6034") = 0xFFFF0000;
EntityCallback D_800A6038 asm("D_800A6038") = (EntityCallback)FinnSetInitState;

/* .data 0x8009CAEC..0x8009CB00: sprite list, null-terminated. */
u32 D_8009CAEC[5] asm("D_8009CAEC") = {
    SPR_KLAY_CAR_DRIVE, 0x1B280858, 0x5A088840, 0x0AA18900, 0x00000000,
};
