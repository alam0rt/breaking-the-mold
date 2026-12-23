#include "common.h"
#include "Game/asset_ids.h"
#include "Game/entity.h"

extern void FinnStateInit_SetSpriteByAngle();
extern void FinnDeathExplosion();
extern void FinnStateInit_SetTimerAndTick();

/*
 * src/cxx/glide.cc holds this file as C++ classes (all but the private base-class
 * copies at the end) and every function matches. The functions still written in
 * C here are the ones the PC port compiles.
 */

/* gp_rel sdata: strong initialized defs live in the address-ordered block at the
 * end of this file (sdata-under-split Phase 4). Forward declarations here. */

INCLUDE_ASM("build/cxx", CreateGlidePlayerEntity); /* src/cxx/glide.cc */

INCLUDE_ASM("build/cxx", FinnEntityDestroyWithSoundCleanup); /* src/cxx/glide_basics.cc */

INCLUDE_ASM("build/cxx", FinnSubtileTest_SumLt16); /* src/cxx/glide_basics.cc */

INCLUDE_ASM("build/cxx", FinnSubtileTest_SumGe15); /* src/cxx/glide_basics.cc */

INCLUDE_ASM("build/cxx", FinnSubtileTest_DiffLt16); /* src/cxx/glide_basics.cc */

INCLUDE_ASM("build/cxx", FinnSubtileTest_DiffGe15); /* src/cxx/glide_basics.cc */

/* FinnMainTickHandler: unit spans 0x8006EFC8..0x8006F0A8 — absorbs former split symbols FinnTick_NormalMovementAndInput (Ghidra labels with no external references; merged 2026-07-02). */
INCLUDE_ASM("build/cxx", FinnMainTickHandler); /* src/cxx/glide.cc */

INCLUDE_ASM("build/cxx", FinnTick_LevelExitCountdown); /* src/cxx/glide.cc */

INCLUDE_ASM("build/cxx", FinnEvent_DamageToDeathExplosion); /* src/cxx/glide_basics.cc */

INCLUDE_ASM("build/cxx", FINNEventHandler_DeathExplosion); /* src/cxx/glide_basics.cc */

INCLUDE_ASM("build/cxx", FinnEvent_QueueOnAnimReady); /* src/cxx/glide_basics.cc */

INCLUDE_ASM("build/cxx", FinnVehicleMovementUpdate); /* src/cxx/glide.cc */

INCLUDE_ASM("build/cxx", FinnHandleInput); /* src/cxx/glide.cc */

INCLUDE_ASM("build/cxx", FinnUpdateRotationSprite); /* src/cxx/glide.cc */

/* Initializer that faces the FINN craft by its heading: installs the main tick
 * + damage/death event handlers, converts the 0x400-unit rotation angle (+0x10C)
 * into a 16-way sprite bucket ((angle+0x80)>>8 & 0xF, cached at +0x10E), stashes
 * the sign-extended low byte of the angle in targetY (+0x72), and loads the
 * bucket's sprite from the 16-entry rotation table. */
INCLUDE_ASM("build/cxx", FinnStateInit_SetSpriteByAngle); /* src/cxx/glide_basics.cc */

INCLUDE_ASM("build/cxx", FinnDeathExplosion); /* src/cxx/glide.cc */

INCLUDE_ASM("build/cxx", RunnState_SetAdvanceLevelAndHide); /* src/cxx/glide_basics.cc */

/* Initializer for the level-exit state: arms the down-counter at 0x5C
 * frames, clears the exit-fired flag, and installs FinnTick_LevelExitCountdown
 * as the per-frame tick callback (marker 0xFFFF0000 = direct call). */
INCLUDE_ASM("build/cxx", FinnStateInit_SetTimerAndTick); /* src/cxx/glide_basics.cc */

INCLUDE_ASM("build/cxx", IsTileTypeSolidOrHazard); /* src/cxx/glide_basics.cc */

INCLUDE_ASM("build/cxx", FinnCheckTriggerZones); /* src/cxx/glide.cc */

INCLUDE_ASM("build/cxx", SpawnAngledProjectile); /* src/cxx/glide.cc */

INCLUDE_ASM("build/cxx", GetFinnStateValue_800704F0); /* src/cxx/glide_basics.cc */

INCLUDE_ASM("build/cxx", SetFinnStateValue_800704FC); /* src/cxx/glide_basics.cc */

INCLUDE_ASM("build/cxx", FinnNoopCallback_80070504); /* src/cxx/glide_basics.cc */

INCLUDE_ASM("build/cxx", FinnNoopCallback_8007050C); /* src/cxx/glide_basics.cc */

INCLUDE_ASM("build/cxx", EntityDestructor_Simple13); /* src/cxx/glide_basics.cc */

INCLUDE_ASM("build/cxx", FreeEntityNoTeardown_80070548); /* src/cxx/glide_basics.cc */
u32 D_800A5F7C[2] asm("D_800A5F7C") = {0x32444E45, 0x00000000};
u32 D_800A5F84 asm("D_800A5F84") = 0xFFFF0000;
EntityCallback D_800A5F88 asm("D_800A5F88") = (EntityCallback)FinnStateInit_SetSpriteByAngle;
u32 FINN_DEATH_EXPLOSION_STATE_MARKER asm("D_800A5F8C") = 0xFFFF0000;
EntityCallback FINN_DEATH_EXPLOSION_STATE_CALLBACK asm("D_800A5F90") = (EntityCallback)FinnDeathExplosion;
u32 D_800A5F94 asm("D_800A5F94") = 0xFFFF0000;
EntityCallback D_800A5F98 asm("D_800A5F98") = (EntityCallback)FinnStateInit_SetTimerAndTick;

/* .data 0x8009CA34..0x8009CABC: rotation sprite ids at +0 and +72
 * (FINN_ROTATION_SPRITE_TABLE). */
u32 D_8009CA34[34] asm("D_8009CA34") = {
    SPR_SUB_TRAVEL_01, SPR_SUB_TRAVEL_02, SPR_SUB_TRAVEL_03, SPR_SUB_TRAVEL_04,
    SPR_SUB_TRAVEL_05, SPR_SUB_TRAVEL_06, SPR_SUB_TRAVEL_07, SPR_SUB_TRAVEL_08,
    SPR_SUB_TRAVEL_09, SPR_SUB_TRAVEL_10, SPR_SUB_TRAVEL_11, SPR_SUB_TRAVEL_12,
    SPR_SUB_TRAVEL_13, SPR_SUB_TRAVEL_14, SPR_SUB_TRAVEL_15, SPR_SUB_TRAVEL_16,
    SPR_SUB_DIE, 0x00000000, SPR_SUB_TRAVEL_01, SPR_SUB_TRAVEL_02,
    SPR_SUB_TRAVEL_03, SPR_SUB_TRAVEL_04, SPR_SUB_TRAVEL_05, SPR_SUB_TRAVEL_06,
    SPR_SUB_TRAVEL_07, SPR_SUB_TRAVEL_08, SPR_SUB_TRAVEL_09, SPR_SUB_TRAVEL_10,
    SPR_SUB_TRAVEL_11, SPR_SUB_TRAVEL_12, SPR_SUB_TRAVEL_13, SPR_SUB_TRAVEL_14,
    SPR_SUB_TRAVEL_15, SPR_SUB_TRAVEL_16,
};
asm(".globl D_8009CA7C\n.set D_8009CA7C, D_8009CA34 + 72\n");
