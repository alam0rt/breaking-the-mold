/*
 * src/cxx/finn.cc holds this file as C++ classes (all but the private base-class
 * copies at the end) and every function matches. The functions still written in
 * C here are the ones the PC port compiles.
 */
#include "common.h"
#include "functions.h"
#include "Game/entity.h"
#include "Game/entity_events.h"
#include "Game/callback_slot.h"

extern u8 *g_pBlbHeapBase;

INCLUDE_ASM("build/cxx", CreateFinnPlayerEntity); /* src/cxx/finn.cc */

extern u8 D_80011E14[];
void FinnDestroyWithSoundCleanup(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_80011E14;
    StopSPUVoice(*(s32 *)(e + 0x110));
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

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
void *FinnGetInput(u8 *e) {
    return *(void **)(e + 0x100);
}

void FinnSetInput(u8 *e, void *input) {
    *(void **)(e + 0x100) = input;
}

void NopStub_80074f24(void) {
}

void NopStub_80074f2c(void) {
}

extern u8 D_80011E34[];
extern void FreeEntityNoTeardown_80074f68(u8 *e, s32 arg);
void FinnDestroyCallback_Vtable0x80011e34(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_80011E34;
    if (flags & 1) {
        FreeEntityNoTeardown_80074f68(e, 0x1C);
    }
}

void FreeEntityNoTeardown_80074f68(u8 *e, s32 arg) {
    FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
}
extern void FinnState_Spawn();
extern void FinnSetActiveState();
extern void FinnSetTurnState();
extern void FinnSetInitState();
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
