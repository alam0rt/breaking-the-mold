/*
 * src/cxx/glide.cc holds this file as C++ classes (all but the private base-class
 * copies at the end) and every function matches. The functions still written in
 * C here are the ones the PC port compiles.
 */
#include "common.h"
#include "functions.h"
#include "Game/callback_slot.h"
#include "Game/fsm_dispatch.h"
#include "Game/finn_entities.h"
#include "globals.h"

extern void *g_pBlbHeapBase;
extern void EntitySetRenderFlags(Entity *e, u32 flags);
extern u8 FINN_SIMPLE_ALLOC_VTABLE_1D14[] asm("D_80011D14");
extern void FreeEntityNoTeardown_80070548(Entity *e, u32 size);
extern void EntitySetState(Entity *e, u32 marker, EntityCallback fn);
extern void FinnCheckTriggerZones(Entity *e);
extern void FinnHandleInput(Entity *e);
extern void FinnVehicleMovementUpdate(Entity *e);
extern void FinnUpdateRotationSprite(Entity *e);
extern void FinnTick_LevelExitCountdown(Entity *e);

/* gp_rel sdata: strong initialized defs live in the address-ordered block at the
 * end of this file (sdata-under-split Phase 4). Forward declarations here. */
extern u32 FINN_DEATH_EXPLOSION_STATE_MARKER asm("D_800A5F8C");
extern EntityCallback FINN_DEATH_EXPLOSION_STATE_CALLBACK asm("D_800A5F90");

INCLUDE_ASM("build/cxx", CreateGlidePlayerEntity); /* src/cxx/glide.cc */

extern void StopSPUVoice(s32 voice);
extern u8 FINN_SOUND_CLEANUP_VTABLE[] asm("D_80011CF4");

void FinnEntityDestroyWithSoundCleanup(FinnVoiceEntity *e, s32 mode) {
    s32 voice = e->voiceHandle;
    e->sprite.base.collisionVtable = FINN_SOUND_CLEANUP_VTABLE;
    if (voice >= 0) {
        StopSPUVoice(voice);
        e->voiceHandle = -1;
    }
    DestroyEntityAndFreeMemory(&e->sprite, 0);
    if (mode & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)e, 0, 0);
    }
}

s32 FinnSubtileTest_SumLt16(Entity *e) {
    u8 a = *(u8 *)&e->worldX & 0xF;
    u8 b = *(u8 *)&e->worldY & 0xF;
    return (a + b) < 0x10;
}

s32 FinnSubtileTest_SumGe15(Entity *e) {
    u8 a = *(u8 *)&e->worldX & 0xF;
    u8 b = *(u8 *)&e->worldY & 0xF;
    return !((a + b) < 0xF);
}

s32 FinnSubtileTest_DiffLt16(Entity *e) {
    s32 a = (s32)(*(u8 *)&e->worldX & 0xF) + 0xF;
    s32 b = *(u8 *)&e->worldY & 0xF;
    return (a - b) < 0x10;
}

s32 FinnSubtileTest_DiffGe15(Entity *e) {
    s32 a = (s32)(*(u8 *)&e->worldX & 0xF) + 0xF;
    s32 b = *(u8 *)&e->worldY & 0xF;
    return !((a - b) < 0xF);
}

/* FinnMainTickHandler: unit spans 0x8006EFC8..0x8006F0A8 — absorbs former split symbols FinnTick_NormalMovementAndInput (Ghidra labels with no external references; merged 2026-07-02). */
INCLUDE_ASM("build/cxx", FinnMainTickHandler); /* src/cxx/glide.cc */

INCLUDE_ASM("build/cxx", FinnTick_LevelExitCountdown); /* src/cxx/glide.cc */

s32 FinnEvent_DamageToDeathExplosion(Entity *e, u32 ev, u32 a2, u32 a3) {
    if ((ev & 0xFFFF) == EVT_DAMAGE) {
        EntitySetState(e, FINN_DEATH_EXPLOSION_STATE_MARKER, FINN_DEATH_EXPLOSION_STATE_CALLBACK);
    }
    return 0;
}

s32 FINNEventHandler_DeathExplosion(Entity *e, u32 ev) {
    u32 m = ev & 0xFFFF;
    if (m == EVT_DAMAGE) {
        EntitySetState(e, FINN_DEATH_EXPLOSION_STATE_MARKER, FINN_DEATH_EXPLOSION_STATE_CALLBACK);
    }
    if (m == EVT_ANIM_END) {
        EntityProcessCallbackQueue(e);
    }
    return 0;
}

s32 FinnEvent_QueueOnAnimReady(Entity *e, u32 ev) {
    if ((ev & 0xFFFF) == EVT_ANIM_END) {
        EntityProcessCallbackQueue(e);
    }
    return 0;
}

INCLUDE_ASM("build/cxx", FinnVehicleMovementUpdate); /* src/cxx/glide.cc */

INCLUDE_ASM("build/cxx", FinnHandleInput); /* src/cxx/glide.cc */

INCLUDE_ASM("build/cxx", FinnUpdateRotationSprite); /* src/cxx/glide.cc */

extern void FinnMainTickHandler();
extern u32 FINN_ROTATION_SPRITE_TABLE[] asm("D_8009CA7C");

/* Initializer that faces the FINN craft by its heading: installs the main tick
 * + damage/death event handlers, converts the 0x400-unit rotation angle (+0x10C)
 * into a 16-way sprite bucket ((angle+0x80)>>8 & 0xF, cached at +0x10E), stashes
 * the sign-extended low byte of the angle in targetY (+0x72), and loads the
 * bucket's sprite from the 16-entry rotation table. */
void FinnStateInit_SetSpriteByAngle(FinnAngleEntity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();
    s16 angle;
    u8 bucket;

    do {} while (0);
    fn = (void (*)())FinnMainTickHandler;
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = slot.s;
    fn = (void (*)())FinnEvent_DamageToDeathExplosion;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.eventMarker = slot.s;
    angle = e->rotationAngle;
    bucket = ((s32)(angle + 0x80) >> 8) & 0xF;
    e->spriteBucket = bucket;
    e->sprite.base.targetY = (s8)angle;
    SetEntitySpriteId((Entity *)e, FINN_ROTATION_SPRITE_TABLE[bucket], 1);
}

INCLUDE_ASM("build/cxx", FinnDeathExplosion); /* src/cxx/glide.cc */

void RunnState_SetAdvanceLevelAndHide(Entity *e) {
    g_pGameState->advance_level_flag = 1;
    EntitySetRenderFlags(e, 0);
}

/* Initializer for the level-exit state: arms the down-counter at 0x5C
 * frames, clears the exit-fired flag, and installs FinnTick_LevelExitCountdown
 * as the per-frame tick callback (marker 0xFFFF0000 = direct call). */
void FinnStateInit_SetTimerAndTick(FinnLevelExitEntity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();
    e->exitFlag = 0;
    e->exitTimer = 0x5C;
    do {} while (0);
    fn = (void (*)())FinnTick_LevelExitCountdown;
    do {} while (0);
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = slot.s;
}

s32 IsTileTypeSolidOrHazard(s32 unused, u8 *tilePtr) {
    u8 tile = *tilePtr;
    if ((u8)(tile + 0x4B) < 3) return 1;
    if (tile == 0xC9 || tile == 0xCB || (u8)(tile + 0x23) < 3) return 1;
    return 0;
}

INCLUDE_ASM("build/cxx", FinnCheckTriggerZones); /* src/cxx/glide.cc */

INCLUDE_ASM("build/cxx", SpawnAngledProjectile); /* src/cxx/glide.cc */

u32 GetFinnStateValue_800704F0(FinnStateValueEntity *e) {
    return e->stateValue;
}

void SetFinnStateValue_800704FC(FinnStateValueEntity *e, u32 val) {
    e->stateValue = val;
}

void FinnNoopCallback_80070504(void) {
}

void FinnNoopCallback_8007050C(void) {
}

void EntityDestructor_Simple13(Entity *entity, u32 flag) {
    entity->collisionVtable = FINN_SIMPLE_ALLOC_VTABLE_1D14;
    if (flag & 1) {
        FreeEntityNoTeardown_80070548(entity, 0x1C);
    }
}

void FreeEntityNoTeardown_80070548(Entity *e, u32 size) {
    FreeFromHeap(g_pBlbHeapBase, (u8 *)e, 0, 0);
}
extern void FinnDeathExplosion();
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
