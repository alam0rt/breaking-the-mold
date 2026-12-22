/*
 * src/cxx/runn.cc holds this file as C++ classes (all but the private base-class
 * copies at the end) and every function matches. The functions still written in
 * C here are the ones the PC port compiles.
 */
#include "common.h"
#include "functions.h"
#include "Game/entity.h"
#include "Game/entity_events.h"
#include "Game/callback_slot.h"

extern u8 *g_pBlbHeapBase;

INCLUDE_ASM("build/cxx", InitScaledSpriteEntity); /* src/cxx/runn.cc */

INCLUDE_ASM("build/cxx", BossCollision_SpawnDebrisAndLayers); /* src/cxx/runn.cc */

INCLUDE_ASM("build/cxx", CreateRunnPlayerEntity); /* src/cxx/runn.cc */

extern u8 D_80011DB4[];
void EntityDestructor_WithSPUStopAndFree(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_80011DB4;
    StopSPUVoice(*(s32 *)(e + 0x10C));
    *(s32 *)(e + 0x10C) = -1;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

extern void UpdateEntitySoundPanning(Entity *e, s32 arg);
extern void RunnSteeringTick(Entity *e);
extern void EntityUpdateCallback(Entity *e);

void EntityTick_ScaledSpriteWithSound(u8 *e) {
    UpdateEntitySoundPanning((Entity *)e, *(s32 *)(e + 0x10C));
    RunnSteeringTick((Entity *)e);
    EntityUpdateCallback((Entity *)e);
}

extern void EntitySetState(Entity *e, u32 marker, void *fn);
extern u32 D_800A6004 asm("D_800A6004");
extern EntityCallback D_800A6008 asm("D_800A6008");
s32 RunnEventHandler_TouchTrigger(Entity *e, s32 eventId, s32 a2, s32 a3) {
    if ((eventId & 0xFFFF) == 0x1000) {
        EntitySetState(e, D_800A6004, D_800A6008);
    }
    return 0;
}

s32 RunnEventHandler_TriggerWithCallback(Entity *e, s32 eventId, s32 a2, s32 a3) {
    if ((eventId & 0xFFFF) == 0x1000) {
        EntitySetState(e, D_800A6004, D_800A6008);
    }
    if ((eventId & 0xFFFF) == 2) {
        EntityProcessCallbackQueue(e);
    }
    return 0;
}

s32 RunnEventHandler_QueueProcess(Entity *e, s32 eventId, s32 a2, s32 a3) {
    if ((eventId & 0xFFFF) == 2) {
        EntityProcessCallbackQueue(e);
    }
    return 0;
}

INCLUDE_ASM("build/cxx", RunnVerticalMovementUpdate); /* src/cxx/runn.cc */

INCLUDE_ASM("build/cxx", RunnSteeringTick); /* src/cxx/runn.cc */

extern void SetEntitySpriteId(Entity *e, u32 spriteId, s32 flags);

void RunnSetIdleState(u8 *e) {
    PadSlot slot;
    s16 m1;
    register void (*fn)() PSX_REG("$3");
    do {
        e[0x108] = 0;
    } while (0);
    fn = (void (*)())RunnEventHandler_TouchTrigger;
    __asm__ __volatile__("" : : "r"(fn));
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x08) = slot.s;
    SetEntitySpriteId((Entity *)e, SPR_KLAYMEN_YNT_SUB_IDLE, 1);
}

INCLUDE_ASM("build/cxx", RunnSetInitState); /* src/cxx/runn.cc */

INCLUDE_ASM("build/cxx", RunnSetActiveState); /* src/cxx/runn.cc */

INCLUDE_ASM("build/cxx", RunnAnimationEndCallback); /* src/cxx/runn.cc */

/* Accessors for the input pointer at +0x100; nothing calls them. */
void *RunnGetInput(u8 *e) {
    return *(void **)(e + 0x100);
}

void RunnSetInput(u8 *e, void *input) {
    *(void **)(e + 0x100) = input;
}

INCLUDE_ASM("build/cxx", DestroyEntityWithFlags); /* src/cxx/runn.cc */

void NopStub_8007408c(void) {
}

void NopStub_80074094(void) {
}

extern u8 D_80011DF4[];
extern void FreeEntityNoTeardown_800740d0(u8 *e, s32 arg);
void FinnDestroyCallback_Simple(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_80011DF4;
    if (flags & 1) {
        FreeEntityNoTeardown_800740d0(e, 0x1C);
    }
}

void FreeEntityNoTeardown_800740d0(u8 *e, s32 arg) {
    FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
}
extern void RunnSetIdleState();
extern void RunnSetInitState();
extern void RunnSetActiveState();
u32 D_800A5FF4[2] asm("D_800A5FF4") = {0x32444E45, 0x00000000};
u32 D_800A5FFC asm("D_800A5FFC") = 0xFFFF0000;
EntityCallback D_800A6000 asm("D_800A6000") = (EntityCallback)RunnSetIdleState;
u32 D_800A6004 asm("D_800A6004") = 0xFFFF0000;
EntityCallback D_800A6008 asm("D_800A6008") = (EntityCallback)RunnSetActiveState;
u32 D_800A600C asm("D_800A600C") = 0xFFFF0000;
EntityCallback D_800A6010 asm("D_800A6010") = (EntityCallback)RunnSetInitState;

/* .data 0x8009CADC..0x8009CAEC: sprite list, null-terminated. */
u32 D_8009CADC[4] asm("D_8009CADC") = {
    SPR_KLAYMEN_YNT_SUB_IDLE, SPR_KLAYMEN_YNT_SUB_SHOT_1, SPR_KLAYMEN_YNT_SUB_DIE, 0x00000000,
};
