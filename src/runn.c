#include "common.h"
#include "Game/asset_ids.h"
#include "Game/entity.h"

extern void RunnSetIdleState();
extern void RunnSetActiveState();
extern void RunnSetInitState();

/*
 * src/cxx/runn.cc holds this file as C++ classes (all but the private base-class
 * copies at the end) and every function matches. The functions still written in
 * C here are the ones the PC port compiles.
 */

INCLUDE_ASM("build/cxx", InitScaledSpriteEntity); /* src/cxx/runn.cc */

INCLUDE_ASM("build/cxx", BossCollision_SpawnDebrisAndLayers); /* src/cxx/runn.cc */

INCLUDE_ASM("build/cxx", CreateRunnPlayerEntity); /* src/cxx/runn.cc */

INCLUDE_ASM("build/cxx", EntityDestructor_WithSPUStopAndFree); /* src/cxx/runn_basics.cc */

INCLUDE_ASM("build/cxx", EntityTick_ScaledSpriteWithSound); /* src/cxx/runn_basics.cc */

INCLUDE_ASM("build/cxx", RunnEventHandler_TouchTrigger); /* src/cxx/runn_basics.cc */

INCLUDE_ASM("build/cxx", RunnEventHandler_TriggerWithCallback); /* src/cxx/runn_basics.cc */

INCLUDE_ASM("build/cxx", RunnEventHandler_QueueProcess); /* src/cxx/runn_basics.cc */

INCLUDE_ASM("build/cxx", RunnVerticalMovementUpdate); /* src/cxx/runn.cc */

INCLUDE_ASM("build/cxx", RunnSteeringTick); /* src/cxx/runn.cc */

INCLUDE_ASM("build/cxx", RunnSetIdleState); /* src/cxx/runn_basics.cc */

INCLUDE_ASM("build/cxx", RunnSetInitState); /* src/cxx/runn.cc */

INCLUDE_ASM("build/cxx", RunnSetActiveState); /* src/cxx/runn.cc */

INCLUDE_ASM("build/cxx", RunnAnimationEndCallback); /* src/cxx/runn.cc */

/* Accessors for the input pointer at +0x100; nothing calls them. */
INCLUDE_ASM("build/cxx", RunnGetInput); /* src/cxx/runn_basics.cc */

INCLUDE_ASM("build/cxx", RunnSetInput); /* src/cxx/runn_basics.cc */

INCLUDE_ASM("build/cxx", DestroyEntityWithFlags); /* src/cxx/runn.cc */

INCLUDE_ASM("build/cxx", NopStub_8007408c); /* src/cxx/runn_basics.cc */

INCLUDE_ASM("build/cxx", NopStub_80074094); /* src/cxx/runn_basics.cc */

INCLUDE_ASM("build/cxx", FinnDestroyCallback_Simple); /* src/cxx/runn_basics.cc */

INCLUDE_ASM("build/cxx", FreeEntityNoTeardown_800740d0); /* src/cxx/runn_basics.cc */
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
