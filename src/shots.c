#include "common.h"
#include "Game/anim_frame_events.h"
#include "Game/asset_ids.h"
#include "functions.h"
#include "Game/callback_slot.h"
#include "Game/fsm_dispatch.h"
#include "Game/boss_entities.h"
#include "Game/spracc_records.h"
#include "globals.h"

extern void *g_pBlbHeapBase;
extern void SetEntityFacingDirection(Entity *e, s32 dir);
extern void EntitySetState(Entity *e, u32 marker, EntityCallback fn);
extern void MonkeyMageState_Idle(Entity *e);

extern u8 D_8009C09C[];
extern u8 D_8009C11C[];

s16 func_8004F098(s32 arg0) {
    char a;
    s32 sign;
    u32 t;
    u32 new_var;
    s32 r;
    a = arg0;
    sign = 0;
    if ((u32)(a & 0xFF) >= 0x80) {
        a = arg0 - 0x80;
        sign = 1;
    }
    t = a & 0xFF;
    if (t == 0x40) {
        r = 0x100;
    } else if (t < 0x40) {
        r = D_8009C09C[t];
    } else {
        r = *(D_8009C11C - (new_var = t));
    }
    if ((sign & 0xFF) != 0) {
        r = -r;
    }
    return (s16)r;
}

s16 func_8004F114(s32 arg0) {
    char a;
    s32 sign;
    u32 t;
    u32 new_var;
    s32 r;
    a = arg0 + 0x40;
    sign = 0;
    if ((u32)(a & 0xFF) >= 0x80) {
        a = arg0 - 0x40;
        sign = 1;
    }
    t = a & 0xFF;
    if (t == 0x40) {
        r = 0x100;
    } else if (t < 0x40) {
        r = D_8009C09C[t];
    } else {
        r = *(D_8009C11C - (new_var = t));
    }
    if ((sign & 0xFF) != 0) {
        r = -r;
    }
    return (s16)r;
}

INCLUDE_ASM("build/cxx", VectorToAngle); /* src/cxx/shots_homing.cc */

INCLUDE_ASM("build/cxx", ScaleByCosine); /* src/cxx/shots_homing.cc */

INCLUDE_ASM("build/cxx", ScaleBySine); /* src/cxx/shots_homing.cc */

INCLUDE_ASM("build/cxx", VectorToAngle2); /* src/cxx/shots_homing.cc */

extern s32 csqrt(s32 x);

s32 CalculateVectorMagnitude(s16 x, s16 y) {
    return (csqrt((x * x + y * y) << 12) << 4) >> 16;
}

INCLUDE_ASM("build/cxx", InitScaledEntityWithSprite); /* src/cxx/phoenix.cc */

INCLUDE_ASM("build/cxx", ProjectileUpdateWithCleanup); /* src/cxx/shots_made.cc */

void EntityMoveHorizontalByFacing(u8 *e) {
    s16 x;
    if (e[0x74] != 0) {
        x = *(u16 *)(e + 0x68) - 0xA;
    } else {
        x = *(u16 *)(e + 0x68) + 0xA;
    }
    *(s16 *)(e + 0x68) = x;
}

INCLUDE_ASM("build/cxx", InitPhoenixHandProjectile); /* src/cxx/phoenix.cc */

extern u8 D_800115A8[];
void GenericEntityDestroyCallback(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_800115A8;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

INCLUDE_ASM("build/cxx", EnemyAIUpdateWithRandomization); /* src/cxx/phoenix.cc */

s32 EntityEvent_ClearTargetOnDestroy(u8 *e, s32 eventId, s32 arg, s32 source) {
    if ((eventId & 0xFFFF) == 0x1009) {
        if (source == *(s32 *)(e + 0x108)) {
            *(s32 *)(e + 0x108) = 0;
        }
    }
    return 0;
}

s32 EntityEventHandler_TokenReleaseAndQueueTick(Entity *e, s32 eventId, s32 a2, s32 source) {
    if ((eventId & 0xFFFF) == 0x1009) {
        if (source == *(s32 *)((u8 *)e + 0x108)) {
            *(s32 *)((u8 *)e + 0x108) = 0;
        }
    }
    if ((eventId & 0xFFFF) == 2) {
        EntityProcessCallbackQueue(e);
    }
    return 0;
}

INCLUDE_ASM("build/cxx", HomingProjectile_TrackTarget); /* src/cxx/shots_homing.cc */

INCLUDE_ASM("build/cxx", FindNearestTargetEntity); /* src/cxx/shots_homing.cc */

extern void SetEntitySpriteId(Entity *e, u32 spriteId, s32 flags);

void PhoenixHandState_Fly(u8 *e) {
    PadSlot slot;
    s16 m1;
    register void (*fn)() PSX_REG("$3");
    SetEntitySpriteId((Entity *)e, 0x9158A0F6, 1);
    fn = (void (*)())EntityEvent_ClearTargetOnDestroy;
    __asm__ __volatile__("" : : "r"(fn));
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x08) = slot.s;
}

void PhoenixHandState_Turn(u8 *e) {
    PadSlot slot;
    s16 m1;
    register void (*fn)() PSX_REG("$3");
    SetEntityFacingDirection((Entity *)e, 2);
    SetEntitySpriteId((Entity *)e, 0x9918A8E2, 1);
    fn = (void (*)())EntityEventHandler_TokenReleaseAndQueueTick;
    __asm__ __volatile__("" : : "r"(fn));
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x08) = slot.s;
    fn = (void (*)())PhoenixHandState_Fly;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x98) = slot.s;
}

INCLUDE_ASM("build/cxx", InitEntity_ScaledSprite1); /* src/cxx/shots_made.cc */

INCLUDE_ASM("build/cxx", EnemyTickWithCollisionAndOffscreen); /* src/cxx/shots_made.cc */

void MoveEntityForward5px(u8 *e) {
    s16 x;
    if (e[0x74] != 0) {
        x = *(u16 *)(e + 0x68) - 5;
    } else {
        x = *(u16 *)(e + 0x68) + 5;
    }
    *(s16 *)(e + 0x68) = x;
}

extern u8 D_80011568[];
extern u8 D_8009BBFC[];
extern Entity *InitEntityWithSprite(Entity *e, u8 *sprites, s32 z, s16 x, s16 y);
extern void HomingProjectileTick(Entity *e);
extern void EntityTick_CollisionWithTimerTransition(Entity *e);
extern s32 ScaleXByEntityScale(Entity *e, s16 x);
extern s32 ScaleYByEntityScale(Entity *e, s16 y);
extern s32 GetTPage(s32 tp, s32 abr, s32 x, s32 y);

/* Projectiles emitted by the green jumping skullmonkey. */
Entity *InitProjectileWithTimer(Entity *e, s16 x, s16 y, s32 direction, s32 scale) {
    RenderSpriteObj *spr;
    PadSlot slot;
    s16 m1;
    s32 vx, vy;
    void (*fn)();

    InitEntityWithSprite(e, D_8009BBFC, 0x3C8, x, y);
    e->collisionVtable = D_80011568;
    do {} while (0);
    fn = HomingProjectileTick;
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->renderMarker = slot.s;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = EntityTick_CollisionWithTimerTransition;
    *(CallbackSlot *)&e->tickMarker = slot.s;
    if (scale != 0x10000) {
        e->scaleRender = scale;
        e->scaleRender2 = scale;
        e->scalePowerupX = scale;
        e->scalePowerupY = scale;
        do {} while (0);
        fn = (void (*)())ScaleXByEntityScale;
        slot.s.markerLo = 0;
        slot.s.markerHi = m1;
        slot.s.fn = fn;
        *(CallbackSlot *)&e->moveMarkerX = slot.s;
        slot.s.markerLo = 0;
        slot.s.markerHi = m1;
        slot.s.fn = (void (*)())ScaleYByEntityScale;
        *(CallbackSlot *)&e->moveMarkerY = slot.s;
    }
    spr = e->spriteContext;
    vx = spr->vramX;
    vy = spr->vramY;
    spr->tpage = GetTPage(spr->colorMode, 1, vx & ~0x3F, vy & ~0xFF);
    *(u16 *)((u8 *)e + 0x102) = 2;
    ((u8 *)e)[0x100] = direction;
    ((u8 *)e)[0x104] = 20;
    *(u16 *)((u8 *)e + 0x106) = (rand() & 7) + 300;
    ((u8 *)e)[0x108] = 0;
    return e;
}

INCLUDE_ASM("build/cxx", EntityTick_CollisionWithTimerTransition); /* src/cxx/burning.cc */

s32 EntityCollision_ProcessQueueOnly(Entity *e, s32 eventId, s32 a2, s32 a3) {
    if ((eventId & 0xFFFF) == 2) {
        EntityProcessCallbackQueue(e);
    }
    return 0;
}

INCLUDE_ASM("build/cxx", HomingProjectileTick); /* src/cxx/shots_homing.cc */

void ProjectileDeactivate(u8 *e);
s32 EntityCollision_ProcessQueueOnly();

void ProjectileEnterActiveState(u8 *e) {
    PadSlot slot;
    s16 m1;
    register void (*fn)() PSX_REG("$3");
    e[0x104] = 0xFF;
    SetEntitySpriteId((Entity *)e, 0x9C6584D2, 1);
    fn = (void (*)())EntityCollision_ProcessQueueOnly;
    __asm__ __volatile__("" : : "r"(fn));
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x08) = slot.s;
    fn = (void (*)())ProjectileDeactivate;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x98) = slot.s;
}

void ProjectileDeactivate(u8 *e) {
    u8 *sc = *(u8 **)(e + 0x34);
    sc[0xA] = 0;
    e[0xF1] = 0;
    e[0x108] = 1;
}

INCLUDE_ASM("build/cxx", InitEntity_ScaledAnimated1); /* src/cxx/shots_made.cc */

INCLUDE_ASM("build/cxx", ProjectileEntityTick); /* src/cxx/shots.cc */

void ProjectileMoveHorizontal(u8 *e) {
    s16 x;
    if (e[0x74] != 0) {
        x = *(u16 *)(e + 0x68) - 5;
    } else {
        x = *(u16 *)(e + 0x68) + 5;
    }
    *(s16 *)(e + 0x68) = x;
}

INCLUDE_ASM("build/cxx", InitBadDog); /* src/cxx/shots_made.cc */

INCLUDE_ASM("build/cxx", EntityTick_WithParticleSpawn); /* src/cxx/foe_deaths.cc */

INCLUDE_ASM("build/cxx", HomingMissileTrackTarget); /* src/cxx/shots_homing.cc */

extern void ApplyAnimationPositionOffsets();
extern void BadDogState_Idle();
extern void EntityEventHandlerIdle();
void BadDogState_Shot3(u8 *e) {
    TripadSlot slot;
    s16 m1;
    void (*fn)();
    do {
        fn = (void (*)())ApplyAnimationPositionOffsets;
        __asm__ __volatile__("" : : "r"(fn));
        m1 = -1;
        slot.s.markerLo = 0; slot.s.markerHi = m1; slot.s.fn = fn;
        *(CallbackSlot *)(e + 0x1C) = slot.s;
    } while (0);
    fn = (void (*)())EntityEventHandlerIdle;
    __asm__ __volatile__("" : : "r"(fn));
    slot.s.markerLo = 0; slot.s.markerHi = m1; slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x08) = slot.s;
    SetEntitySpriteId((Entity *)e, SPR_BAD_DOG_SHOT_3, 1);
    fn = (void (*)())BadDogState_Idle;
    __asm__ __volatile__("" : : "r"(fn));
    slot.s.markerLo = 0; slot.s.markerHi = m1; slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x98) = slot.s;
}
void BadDogState_Shot1(u8 *e) {
    TripadSlot slot;
    s16 m1;
    void (*fn)();
    do {
        fn = (void (*)())ApplyAnimationPositionOffsets;
        __asm__ __volatile__("" : : "r"(fn));
        m1 = -1;
        slot.s.markerLo = 0; slot.s.markerHi = m1; slot.s.fn = fn;
        *(CallbackSlot *)(e + 0x1C) = slot.s;
    } while (0);
    fn = (void (*)())EntityEventHandlerIdle;
    __asm__ __volatile__("" : : "r"(fn));
    slot.s.markerLo = 0; slot.s.markerHi = m1; slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x08) = slot.s;
    SetEntitySpriteId((Entity *)e, SPR_BAD_DOG_SHOT, 1);
    fn = (void (*)())BadDogState_Idle;
    __asm__ __volatile__("" : : "r"(fn));
    slot.s.markerLo = 0; slot.s.markerHi = m1; slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x98) = slot.s;
}
void BadDogState_Shot2(u8 *e) {
    TripadSlot slot;
    s16 m1;
    void (*fn)();
    do {
        fn = (void (*)())ApplyAnimationPositionOffsets;
        __asm__ __volatile__("" : : "r"(fn));
        m1 = -1;
        slot.s.markerLo = 0; slot.s.markerHi = m1; slot.s.fn = fn;
        *(CallbackSlot *)(e + 0x1C) = slot.s;
    } while (0);
    fn = (void (*)())EntityEventHandlerIdle;
    __asm__ __volatile__("" : : "r"(fn));
    slot.s.markerLo = 0; slot.s.markerHi = m1; slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x08) = slot.s;
    SetEntitySpriteId((Entity *)e, SPR_BAD_DOG_SHOT_2, 1);
    fn = (void (*)())BadDogState_Idle;
    __asm__ __volatile__("" : : "r"(fn));
    slot.s.markerLo = 0; slot.s.markerHi = m1; slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x98) = slot.s;
}

INCLUDE_ASM("build/cxx", BadDogState_Idle); /* src/cxx/foe_deaths.cc */

extern void HomingMissileTrackTarget();
void BadDogState_Bite(u8 *e) {
    TripadSlot slot;
    s16 m1;
    void (*fn)();
    do {
        fn = (void (*)())HomingMissileTrackTarget;
        __asm__ __volatile__("" : : "r"(fn));
        m1 = -1;
        slot.s.markerLo = 0; slot.s.markerHi = m1; slot.s.fn = fn;
        *(CallbackSlot *)(e + 0x1C) = slot.s;
    } while (0);
    fn = (void (*)())EntityEventHandlerIdle;
    __asm__ __volatile__("" : : "r"(fn));
    slot.s.markerLo = 0; slot.s.markerHi = m1; slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x08) = slot.s;
    SetEntitySpriteId((Entity *)e, SPR_BAD_DOG_BITE, 1);
    fn = (void (*)())BadDogState_Idle;
    __asm__ __volatile__("" : : "r"(fn));
    slot.s.markerLo = 0; slot.s.markerHi = m1; slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x98) = slot.s;
}

INCLUDE_ASM("build/cxx", InitHomingProjectileEntity); /* src/cxx/shots_made.cc */

INCLUDE_ASM("build/cxx", EntityTickWithAutoDestroy); /* src/cxx/shots_made.cc */

INCLUDE_ASM("build/cxx", ProjectileApplyVelocity); /* src/cxx/shots.cc */

INCLUDE_ASM("build/cxx", InitHamsterShieldEntity); /* src/cxx/shots.cc */

INCLUDE_ASM("build/cxx", ProjectileTickWithLifetime); /* src/cxx/shots.cc */

/* ProjectileZOrderCallback @ 0x80052A68 - on animation event 1, moves the
 * sprite behind (0x3E7) or in front (0x3E9) depending on the event argument. */
INCLUDE_ASM("build/cxx", ProjectileZOrderCallback); /* src/cxx/shots.cc */

INCLUDE_ASM("build/cxx", ProjectileKeyframeEventHandler); /* src/cxx/shots.cc */

INCLUDE_ASM("build/cxx", HudFollowPlayerPosition); /* src/cxx/shots.cc */

INCLUDE_ASM("build/cxx", InitSimpleParameterEntity); /* src/cxx/shots_made.cc */

INCLUDE_ASM("build/cxx", ProjectileTickWithCollision); /* src/cxx/shots_made.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeBallFallCallback); /* src/cxx/shots_made.cc */

INCLUDE_ASM("build/cxx", InitSuperWillieProjectile); /* src/cxx/shots_made.cc */

INCLUDE_ASM("build/cxx", PlayerDeathGrowingTick); /* src/cxx/shots_made.cc */

INCLUDE_ASM("build/cxx", DelayedDeathTimerTick); /* src/cxx/shots_made.cc */

INCLUDE_ASM("build/cxx", DeathAnimationTick); /* src/cxx/shots_made.cc */

INCLUDE_ASM("build/cxx", InitDirectionalPositionEntity); /* src/cxx/shots_made.cc */

INCLUDE_ASM("build/cxx", EntityTickCollisionNotify); /* src/cxx/shots.cc */

INCLUDE_ASM("build/cxx", BouncingProjectileTick); /* src/cxx/path_shot.cc */

INCLUDE_ASM("build/cxx", InitJoeHeadJoeBallRegular); /* src/cxx/shots_made.cc */

extern u8 D_80011468[];
void DestroySoundEntity(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_80011468;
    StopSPUVoice(*(s32 *)(e + 0x100));
    *(s32 *)(e + 0x100) = -1;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

extern u32 D_800A5CB8 asm("D_800A5CB8");
extern EntityCallback D_800A5CBC asm("D_800A5CBC");
void EntityCollisionStateChange(u8 *e) {
    EntityUpdateCallback((Entity *)e);
    if (CollisionCheckWrapper((Entity *)e, 2, 0x1000, 1)) {
        EntitySetState((Entity *)e, D_800A5CB8, D_800A5CBC);
    }
}

INCLUDE_ASM("build/cxx", FallingSoundEntityTick); /* src/cxx/shots_made.cc */

s32 JoeHeadJoeEventHandler(Entity *e, s32 eventId, s32 a2, s32 a3) {
    if ((eventId & 0xFFFF) == 2) {
        EntityProcessCallbackQueue(e);
    }
    return 0;
}

extern void JoeHeadJoeBallStartRolling();

void JoeHeadJoeBallRegularInitState(u8 *e) {
    PadSlot slot;
    s16 m1;
    register void (*fn)() PSX_REG("$3");
    SetEntitySpriteId((Entity *)e, SPR_BOSS_JOEHEAD_EYEBALLS, 1);
    fn = (void (*)())JoeHeadJoeEventHandler;
    __asm__ __volatile__("" : : "r"(fn));
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x08) = slot.s;
    fn = (void (*)())EntityCollisionStateChange;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x00) = slot.s;
    fn = (void (*)())JoeHeadJoeBallStartRolling;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x98) = slot.s;
}

INCLUDE_ASM("build/cxx", JoeHeadJoeBallStartRolling); /* src/cxx/shots_made.cc */

void JoeHeadJoeBallStopSound(u8 *e) {
    StopSPUVoice(*(s32 *)(e + 0x100));
    *(s32 *)(e + 0x100) = -1;
}

extern void JoeHeadJoeState_HideAndNotifyGameState();

void JoeHeadJoeState_EnterCollisionState(u8 *e) {
    PadSlot slot;
    s16 m1;
    register void (*fn)() PSX_REG("$3");
    SetEntitySpriteId((Entity *)e, SPR_BOSS_JOEHEAD_EYEBALLS_FALL, 1);
    fn = (void (*)())JoeHeadJoeEventHandler;
    __asm__ __volatile__("" : : "r"(fn));
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x08) = slot.s;
    fn = (void (*)())EntityCollisionStateChange;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x00) = slot.s;
    fn = (void (*)())JoeHeadJoeState_HideAndNotifyGameState;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x98) = slot.s;
}

INCLUDE_ASM("build/cxx", JoeHeadJoeState_HideAndNotifyGameState); /* src/cxx/shots.cc */

INCLUDE_ASM("build/cxx", InitJoeHeadJoeBallSpiky); /* src/cxx/shots_made.cc */

extern u8 D_80011448[];
void JoeHeadJoeDestroyCallback(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_80011448;
    StopSPUVoice(*(s32 *)(e + 0x104));
    *(s32 *)(e + 0x104) = -1;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

INCLUDE_ASM("build/cxx", JoeHeadJoeTickWithSoundPanning); /* src/cxx/shots_made.cc */

void JoeHeadJoeUpdatePosition(u8 *e) {
    s16 x;
    if (e[0x74] != 0) {
        x = *(u16 *)(e + 0x68) + e[0x100];
    } else {
        x = *(u16 *)(e + 0x68) - e[0x100];
    }
    *(s16 *)(e + 0x68) = x;
}

INCLUDE_ASM("build/cxx", InitJoeHeadJoeBallSpecial); /* src/cxx/shots_made.cc */

extern s32 CollisionCheckWrapper(Entity *e, s32 a1, s32 a2, s32 a3);
void JoeHeadJoeTickWithCollision(u8 *e) {
    EntityUpdateCallback((Entity *)e);
    CollisionCheckWrapper((Entity *)e, 2, 0x1000, 2);
}

s32 JoeHeadJoeEventHandler2(Entity *e, s32 eventId, s32 a2, s32 a3) {
    if ((eventId & 0xFFFF) == 2) {
        EntityProcessCallbackQueue(e);
    }
    return 0;
}

extern u32 D_800A5CD8 asm("D_800A5CD8");
extern EntityCallback D_800A5CDC asm("D_800A5CDC");
s32 JoeHeadJoeEventWithStateTransition(u8 *e, s32 eventId, s32 a2, s32 a3) {
    if ((eventId & 0xFFFF) == 2) {
        EntityProcessCallbackQueue((Entity *)e);
    }
    if ((eventId & 0xFFFF) == 0x1001) {
        EntitySetState((Entity *)e, D_800A5CD8, D_800A5CDC);
    }
    return 0;
}

extern void JoeHeadJoeState_IdleAfterCollision();
void JoeHeadJoeState_CollisionTick(u8 *e) {
    TripadSlot slot;
    s16 m1;
    void (*fn)();
    do {
        fn = (void (*)())JoeHeadJoeTickWithCollision;
        __asm__ __volatile__("" : : "r"(fn));
        m1 = -1;
        slot.s.markerLo = 0; slot.s.markerHi = m1; slot.s.fn = fn;
        *(CallbackSlot *)(e + 0x0) = slot.s;
    } while (0);
    fn = (void (*)())JoeHeadJoeEventWithStateTransition;
    __asm__ __volatile__("" : : "r"(fn));
    slot.s.markerLo = 0; slot.s.markerHi = m1; slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x08) = slot.s;
    SetEntitySpriteId((Entity *)e, SPR_OBJECT_BUBBLE_BOUNCE_RISE, 1);
    fn = (void (*)())JoeHeadJoeState_IdleAfterCollision;
    __asm__ __volatile__("" : : "r"(fn));
    slot.s.markerLo = 0; slot.s.markerHi = m1; slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x98) = slot.s;
}

extern void JoeHeadJoeClearChildFlag();

void JoeHeadJoeState_IdleAfterCollision(u8 *e) {
    TripadSlot slot;
    s16 m1;
    void (*fn)();
    do {
        fn = (void (*)())EntityUpdateCallback;
        __asm__ __volatile__("" : : "r"(fn));
        m1 = -1;
        slot.s.markerLo = 0;
        slot.s.markerHi = m1;
        slot.s.fn = fn;
        *(CallbackSlot *)(e + 0x00) = slot.s;
    } while (0);
    fn = (void (*)())JoeHeadJoeEventHandler2;
    __asm__ __volatile__("" : : "r"(fn));
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x08) = slot.s;
    SetEntitySpriteId((Entity *)e, SPR_OBJECT_BUBBLE_BOUNCE_BURST, 1);
    fn = (void (*)())JoeHeadJoeClearChildFlag;
    __asm__ __volatile__("" : : "r"(fn));
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)(e + 0x98) = slot.s;
}

INCLUDE_ASM("build/cxx", JoeHeadJoeClearChildFlag); /* src/cxx/shots.cc */

INCLUDE_ASM("build/cxx", InitConditionalStateEntity); /* src/cxx/shots_made.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeTickWithOffscreenCheck); /* src/cxx/shots_made.cc */

void JoeHeadJoeApplyGravity(u8 *e) {
    s32 vel;
    s32 pos;
    vel = *(s32 *)(e + 0x100) + 0x2000;
    *(s32 *)(e + 0x100) = vel;
    if (0x40000 < vel) {
        *(s32 *)(e + 0x100) = 0x40000;
    }
    pos = ((s32)*(s16 *)(e + 0x6A) << 16) + *(u16 *)(e + 0x6E) + *(s32 *)(e + 0x100);
    *(s16 *)(e + 0x6A) = pos >> 16;
    *(s16 *)(e + 0x6E) = pos;
}

INCLUDE_ASM("build/cxx", InitNegativeVelocityEntity); /* src/cxx/shots_made.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeTickWithPlayerMessage); /* src/cxx/shots_made.cc */

void JoeHeadJoeApplyGravitySlow(u8 *e) {
    s32 pos;
    s32 vel;
    pos = ((s32)*(s16 *)(e + 0x6A) << 16) + *(u16 *)(e + 0x6E);
    vel = *(s32 *)(e + 0x100) + 0x1000;
    pos += vel;
    *(s32 *)(e + 0x100) = vel;
    *(s16 *)(e + 0x6A) = pos >> 16;
    *(s16 *)(e + 0x6E) = pos;
}

INCLUDE_ASM("build/cxx", InitEntity_ScaledSprite2); /* src/cxx/shots_made.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeTickWithTimer); /* src/cxx/timed_shot.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeApplyPhysicsWithBounce); /* src/cxx/ball_physics.cc */

extern u8 D_800113C8[];
void EntityDestroyCallback_Vt800113C8(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_800113C8;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

extern u8 D_800113E8[];
void EntityDestroyCallback_Vt800113E8(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_800113E8;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

extern u8 D_80011408[];
void EntityDestroyCallback_Vt80011408(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_80011408;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

extern u8 D_80011428[];
void EntityDestroyCallback_Vt80011428(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_80011428;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

extern u8 D_80011488[];
void EntityDestroyCallback_Vt80011488(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_80011488;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

extern u8 D_800114A8[];
void EntityDestroyCallback_Vt800114A8(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_800114A8;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

extern u8 D_800114C8[];
void EntityDestroyCallback_Vt800114C8(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_800114C8;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

extern u8 D_800114E8[];
void EntityDestroyCallback_Vt800114E8(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_800114E8;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

extern u8 D_80011508[];
void EntityDestroyCallback_Vt80011508(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_80011508;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

extern u8 D_800115E8[];
void EntityDestroyCallback_Vt800115E8(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_800115E8;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

extern u8 D_80011548[];
void EntityDestroyCallback_Vt80011548(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_80011548;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

void EntityDestroyCallback_Vt80011568(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_80011568;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

extern u8 D_80011588[];
void EntityDestroyCallback_Vt80011588(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_80011588;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

extern u8 D_800115C8[];
void EntityDestroyCallback_Vt800115C8(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_800115C8;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

void EntityDestroyCallback_Vt800115E8_800556b8(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_800115E8;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

void NopStub_8005571c(void) {
}

void NopStub_80055724(void) {
}

extern u8 D_80011608[];
extern void FreeEntityNoTeardown_80055760(u8 *e, s32 arg);

void EntityDestroyCallback_Vt80011608(u8 *e, s32 flags) {
    *(void **)(e + 0x18) = D_80011608;
    if (flags & 1) {
        FreeEntityNoTeardown_80055760(e, 0x1C);
    }
}

void FreeEntityNoTeardown_80055760(u8 *e, s32 arg) {
    FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
}

extern void ClayballIndicatorWaitTick();
extern void ClayballIndicatorEventHandler();
extern void MonkeyMageState_Idle();
extern void PhoenixHandState_Fly();
extern void PhoenixHandState_Turn();
extern void ProjectileEnterActiveState();
extern void BadDogState_Shot3();
extern void BadDogState_Shot1();
extern void BadDogState_Shot2();
extern void BadDogState_Bite();
extern void JoeHeadJoeBallRegularInitState();
extern void JoeHeadJoeState_EnterCollisionState();
extern void JoeHeadJoeBallStopSound();
extern void JoeHeadJoeState_CollisionTick();
u32 D_800A5C70[2] asm("D_800A5C70") = {0x32444E45, 0x00000000};
u32 D_800A5C78 asm("D_800A5C78") = 0xFFFF0000;
EntityCallback D_800A5C7C asm("D_800A5C7C") = (EntityCallback)PhoenixHandState_Fly;
u32 D_800A5C80 asm("D_800A5C80") = 0xFFFF0000;
EntityCallback D_800A5C84 asm("D_800A5C84") = (EntityCallback)PhoenixHandState_Turn;
u32 D_800A5C88 asm("D_800A5C88") = 0xFFFF0000;
EntityCallback D_800A5C8C asm("D_800A5C8C") = (EntityCallback)ProjectileEnterActiveState;
u32 D_800A5C90 asm("D_800A5C90") = 0xFFFF0000;
EntityCallback D_800A5C94 asm("D_800A5C94") = (EntityCallback)BadDogState_Shot3;
u32 D_800A5C98 asm("D_800A5C98") = 0xFFFF0000;
EntityCallback D_800A5C9C asm("D_800A5C9C") = (EntityCallback)BadDogState_Shot1;
u32 D_800A5CA0 asm("D_800A5CA0") = 0xFFFF0000;
EntityCallback D_800A5CA4 asm("D_800A5CA4") = (EntityCallback)BadDogState_Shot2;
u32 D_800A5CA8 asm("D_800A5CA8") = 0xFFFF0000;
EntityCallback D_800A5CAC asm("D_800A5CAC") = (EntityCallback)BadDogState_Bite;
u32 D_800A5CB0 asm("D_800A5CB0") = 0xFFFF0000;
EntityCallback D_800A5CB4 asm("D_800A5CB4") = (EntityCallback)JoeHeadJoeBallRegularInitState;
u32 D_800A5CB8 asm("D_800A5CB8") = 0xFFFF0000;
EntityCallback D_800A5CBC asm("D_800A5CBC") = (EntityCallback)JoeHeadJoeState_HideAndNotifyGameState;
u32 D_800A5CC0 asm("D_800A5CC0") = 0xFFFF0000;
EntityCallback D_800A5CC4 asm("D_800A5CC4") = (EntityCallback)JoeHeadJoeState_EnterCollisionState;
u32 D_800A5CC8 asm("D_800A5CC8") = 0xFFFF0000;
EntityCallback D_800A5CCC asm("D_800A5CCC") = (EntityCallback)JoeHeadJoeBallStopSound;
u32 D_800A5CD0 asm("D_800A5CD0") = 0xFFFF0000;
EntityCallback D_800A5CD4 asm("D_800A5CD4") = (EntityCallback)JoeHeadJoeState_CollisionTick;
u32 D_800A5CD8 asm("D_800A5CD8") = 0xFFFF0000;
EntityCallback D_800A5CDC asm("D_800A5CDC") = (EntityCallback)JoeHeadJoeState_IdleAfterCollision;

/* Migrated from .data blob: boss cos/sin + hitbox lookup tables
 * (D_8009BC08..D_8009C174, 1388B, 9 symbols grouped at 4-aligned anchor;
 * D_8009BC0A..D_8009C11C aliased via .set). Supersedes the C11C pilot. */
/* group island: 0-byte pad at 0x8009BC08, 9 aliased symbol(s); anchor D_8009BC08 (1388B). */
u8 D_8009BC08[1388] asm("D_8009BC08") = {
    0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0xFA, 0xFF,
    0x02, 0x00, 0xF5, 0xFF, 0x01, 0x00, 0xEF, 0xFF,
    0x01, 0x00, 0xEA, 0xFF, 0xFF, 0xFF, 0xE8, 0xFF,
    0xFD, 0xFF, 0xE6, 0xFF, 0xFA, 0xFF, 0xE5, 0xFF,
    0xF8, 0xFF, 0xE4, 0xFF, 0xF6, 0xFF, 0xE4, 0xFF,
    0xF4, 0xFF, 0xE5, 0xFF, 0xF2, 0xFF, 0xE6, 0xFF,
    0xEF, 0xFF, 0xE7, 0xFF, 0xEE, 0xFF, 0xE9, 0xFF,
    0xED, 0xFF, 0xEC, 0xFF, 0xEC, 0xFF, 0xEE, 0xFF,
    0xEB, 0xFF, 0xF0, 0xFF, 0xEB, 0xFF, 0xF3, 0xFF,
    0xEB, 0xFF, 0xF6, 0xFF, 0xEC, 0xFF, 0xF9, 0xFF,
    0xEC, 0xFF, 0xFC, 0xFF, 0xED, 0xFF, 0xFE, 0xFF,
    0xEE, 0xFF, 0x01, 0x00, 0xEF, 0xFF, 0x03, 0x00,
    0xF0, 0xFF, 0x06, 0x00, 0xF1, 0xFF, 0x08, 0x00,
    0xF2, 0xFF, 0x0B, 0x00, 0xF4, 0xFF, 0x0D, 0x00,
    0xF5, 0xFF, 0x10, 0x00, 0xF7, 0xFF, 0x13, 0x00,
    0xF9, 0xFF, 0x16, 0x00, 0xFD, 0xFF, 0x17, 0x00,
    0x01, 0x00, 0x19, 0x00, 0x04, 0x00, 0x17, 0x00,
    0x07, 0x00, 0x16, 0x00, 0x0A, 0x00, 0x13, 0x00,
    0x0C, 0x00, 0x10, 0x00, 0x0E, 0x00, 0x0D, 0x00,
    0x10, 0x00, 0x09, 0x00, 0x11, 0x00, 0x05, 0x00,
    0x11, 0x00, 0x01, 0x00, 0x11, 0x00, 0xFD, 0xFF,
    0x11, 0x00, 0xF9, 0xFF, 0x10, 0x00, 0xF5, 0xFF,
    0x10, 0x00, 0xF1, 0xFF, 0x0F, 0x00, 0xED, 0xFF,
    0x0D, 0x00, 0xE8, 0xFF, 0x0C, 0x00, 0xE5, 0xFF,
    0x09, 0x00, 0xE0, 0xFF, 0x06, 0x00, 0xDE, 0xFF,
    0x02, 0x00, 0xDB, 0xFF, 0xFD, 0xFF, 0xD9, 0xFF,
    0xF8, 0xFF, 0xD8, 0xFF, 0xF3, 0xFF, 0xD9, 0xFF,
    0xEE, 0xFF, 0xDA, 0xFF, 0xEA, 0xFF, 0xDB, 0xFF,
    0xE4, 0xFF, 0xDF, 0xFF, 0xE0, 0xFF, 0xE3, 0xFF,
    0xDE, 0xFF, 0xE8, 0xFF, 0xDC, 0xFF, 0xEE, 0xFF,
    0xDB, 0xFF, 0xF4, 0xFF, 0xDB, 0xFF, 0xFB, 0xFF,
    0xDB, 0xFF, 0x00, 0x00, 0xDB, 0xFF, 0x05, 0x00,
    0xDC, 0xFF, 0x0B, 0x00, 0xDF, 0xFF, 0x10, 0x00,
    0xE1, 0xFF, 0x16, 0x00, 0xE5, 0xFF, 0x1A, 0x00,
    0xE9, 0xFF, 0x1F, 0x00, 0xEF, 0xFF, 0x23, 0x00,
    0xF6, 0xFF, 0x26, 0x00, 0xFD, 0xFF, 0x27, 0x00,
    0x05, 0x00, 0x26, 0x00, 0x0D, 0x00, 0x24, 0x00,
    0x14, 0x00, 0x21, 0x00, 0x1B, 0x00, 0x1B, 0x00,
    0x21, 0x00, 0x15, 0x00, 0x25, 0x00, 0x0D, 0x00,
    0x28, 0x00, 0x05, 0x00, 0x29, 0x00, 0xFC, 0xFF,
    0x29, 0x00, 0xF3, 0xFF, 0x28, 0x00, 0xEB, 0xFF,
    0x26, 0x00, 0xE3, 0xFF, 0x22, 0x00, 0xDB, 0xFF,
    0x1D, 0x00, 0xD4, 0xFF, 0x16, 0x00, 0xCF, 0xFF,
    0x0E, 0x00, 0xCA, 0xFF, 0x06, 0x00, 0xC8, 0xFF,
    0xFE, 0xFF, 0xC6, 0xFF, 0xF6, 0xFF, 0xC5, 0xFF,
    0xED, 0xFF, 0xC5, 0xFF, 0xE5, 0xFF, 0xC6, 0xFF,
    0xDE, 0xFF, 0xC8, 0xFF, 0xD7, 0xFF, 0xCC, 0xFF,
    0xD0, 0xFF, 0xD1, 0xFF, 0xCB, 0xFF, 0xD6, 0xFF,
    0xC4, 0xFF, 0xDC, 0xFF, 0xC0, 0xFF, 0xE3, 0xFF,
    0xBB, 0xFF, 0xEC, 0xFF, 0xB9, 0xFF, 0xF5, 0xFF,
    0xB9, 0xFF, 0x00, 0x00, 0xB9, 0xFF, 0x09, 0x00,
    0xBB, 0xFF, 0x11, 0x00, 0xBD, 0xFF, 0x19, 0x00,
    0xC1, 0xFF, 0x22, 0x00, 0xC7, 0xFF, 0x2A, 0x00,
    0xCE, 0xFF, 0x31, 0x00, 0xD5, 0xFF, 0x37, 0x00,
    0xDE, 0xFF, 0x3C, 0x00, 0xE9, 0xFF, 0x40, 0x00,
    0xF3, 0xFF, 0x42, 0x00, 0xFE, 0xFF, 0x43, 0x00,
    0x09, 0x00, 0x42, 0x00, 0x14, 0x00, 0x40, 0x00,
    0x1E, 0x00, 0x3C, 0x00, 0x28, 0x00, 0x38, 0x00,
    0x2F, 0x00, 0x33, 0x00, 0x38, 0x00, 0x2B, 0x00,
    0x3E, 0x00, 0x24, 0x00, 0x46, 0x00, 0x1B, 0x00,
    0x4B, 0x00, 0x12, 0x00, 0x4F, 0x00, 0x06, 0x00,
    0x52, 0x00, 0xFC, 0xFF, 0x52, 0x00, 0xF0, 0xFF,
    0x50, 0x00, 0xE5, 0xFF, 0x4D, 0x00, 0xD9, 0xFF,
    0x48, 0x00, 0xCD, 0xFF, 0x42, 0x00, 0xC2, 0xFF,
    0x38, 0x00, 0xB8, 0xFF, 0x2B, 0x00, 0xAE, 0xFF,
    0x1D, 0x00, 0xA5, 0xFF, 0x0D, 0x00, 0x9E, 0xFF,
    0xFE, 0xFF, 0x9A, 0xFF, 0xEE, 0xFF, 0x98, 0xFF,
    0xDE, 0xFF, 0x98, 0xFF, 0xCF, 0xFF, 0x9C, 0xFF,
    0xBF, 0xFF, 0xA1, 0xFF, 0xB2, 0xFF, 0xA9, 0xFF,
    0xA7, 0xFF, 0xB3, 0xFF, 0x9D, 0xFF, 0xC0, 0xFF,
    0x94, 0xFF, 0xCF, 0xFF, 0x8C, 0xFF, 0xDE, 0xFF,
    0x87, 0xFF, 0xEF, 0xFF, 0x85, 0xFF, 0x02, 0x00,
    0x87, 0xFF, 0x17, 0x00, 0x8B, 0xFF, 0x2A, 0x00,
    0x93, 0xFF, 0x3E, 0x00, 0x9C, 0xFF, 0x4E, 0x00,
    0xAA, 0xFF, 0x60, 0x00, 0xC0, 0xFF, 0x6E, 0x00,
    0xD9, 0xFF, 0x7B, 0x00, 0xF2, 0xFF, 0x7F, 0x00,
    0x0B, 0x00, 0x80, 0x00, 0x21, 0x00, 0x7C, 0x00,
    0x35, 0x00, 0x76, 0x00, 0x48, 0x00, 0x6F, 0x00,
    0x56, 0x00, 0x65, 0x00, 0x69, 0x00, 0x59, 0x00,
    0x77, 0x00, 0x4A, 0x00, 0x85, 0x00, 0x39, 0x00,
    0x8E, 0x00, 0x28, 0x00, 0x97, 0x00, 0x0D, 0x00,
    0x9C, 0x00, 0xF6, 0xFF, 0x9A, 0x00, 0xDE, 0xFF,
    0x95, 0x00, 0xC7, 0xFF, 0x8B, 0x00, 0xB0, 0xFF,
    0x7C, 0x00, 0x98, 0xFF, 0x69, 0x00, 0x85, 0xFF,
    0x54, 0x00, 0x76, 0xFF, 0x41, 0x00, 0x68, 0xFF,
    0x2B, 0x00, 0x5D, 0xFF, 0x10, 0x00, 0x55, 0xFF,
    0xF5, 0xFF, 0x50, 0xFF, 0xDB, 0xFF, 0x52, 0xFF,
    0xC1, 0xFF, 0x58, 0xFF, 0xA3, 0xFF, 0x66, 0xFF,
    0x87, 0xFF, 0x78, 0xFF, 0x70, 0xFF, 0x8D, 0xFF,
    0x5E, 0xFF, 0xA3, 0xFF, 0x4E, 0xFF, 0xBC, 0xFF,
    0x41, 0xFF, 0xDA, 0xFF, 0x3B, 0xFF, 0xF7, 0xFF,
    0x37, 0xFF, 0x19, 0x00, 0x3E, 0xFF, 0x39, 0x00,
    0x49, 0xFF, 0x5B, 0x00, 0x63, 0xFF, 0x77, 0x00,
    0x7F, 0xFF, 0x90, 0x00, 0x9D, 0xFF, 0x9D, 0x00,
    0xBA, 0xFF, 0xA8, 0x00, 0xDC, 0xFF, 0xAD, 0x00,
    0xFF, 0xFF, 0xB0, 0x00, 0x22, 0x00, 0xAF, 0x00,
    0x43, 0x00, 0xAA, 0x00, 0x61, 0x00, 0x9F, 0x00,
    0x7D, 0x00, 0x91, 0x00, 0x94, 0x00, 0x80, 0x00,
    0xAA, 0x00, 0x6C, 0x00, 0xC0, 0x00, 0x49, 0x00,
    0xD0, 0x00, 0x26, 0x00, 0xD8, 0x00, 0x02, 0x00,
    0x01, 0x00, 0x00, 0x00, 0xFE, 0xFF, 0xFD, 0xFF,
    0xFB, 0xFF, 0xFA, 0xFF, 0xF8, 0xFF, 0xF7, 0xFF,
    0xF5, 0xFF, 0xF4, 0xFF, 0xF1, 0xFF, 0xF2, 0xFF,
    0xEE, 0xFF, 0xEF, 0xFF, 0xEA, 0xFF, 0xED, 0xFF,
    0xE7, 0xFF, 0xEA, 0xFF, 0xE3, 0xFF, 0xE8, 0xFF,
    0xE0, 0xFF, 0xE6, 0xFF, 0xDC, 0xFF, 0xE4, 0xFF,
    0xD8, 0xFF, 0xE2, 0xFF, 0xD5, 0xFF, 0xE0, 0xFF,
    0xD1, 0xFF, 0xDE, 0xFF, 0xCD, 0xFF, 0xDD, 0xFF,
    0xC9, 0xFF, 0xDB, 0xFF, 0xC5, 0xFF, 0xDA, 0xFF,
    0xC1, 0xFF, 0xD8, 0xFF, 0xBD, 0xFF, 0xD7, 0xFF,
    0xB9, 0xFF, 0xD6, 0xFF, 0xB5, 0xFF, 0xD5, 0xFF,
    0xB1, 0xFF, 0xD4, 0xFF, 0xAD, 0xFF, 0xD3, 0xFF,
    0xA9, 0xFF, 0xD3, 0xFF, 0xA4, 0xFF, 0xD2, 0xFF,
    0xA0, 0xFF, 0xD1, 0xFF, 0x9C, 0xFF, 0xD1, 0xFF,
    0x98, 0xFF, 0xD1, 0xFF, 0x94, 0xFF, 0xD1, 0xFF,
    0x8F, 0xFF, 0xD1, 0xFF, 0x8B, 0xFF, 0xD1, 0xFF,
    0x87, 0xFF, 0xD1, 0xFF, 0x83, 0xFF, 0xD1, 0xFF,
    0x7F, 0xFF, 0xD1, 0xFF, 0x7A, 0xFF, 0xD2, 0xFF,
    0x76, 0xFF, 0xD3, 0xFF, 0x72, 0xFF, 0xD3, 0xFF,
    0x6E, 0xFF, 0xD4, 0xFF, 0x6A, 0xFF, 0xD5, 0xFF,
    0x66, 0xFF, 0xD6, 0xFF, 0x62, 0xFF, 0xD7, 0xFF,
    0x5E, 0xFF, 0xD8, 0xFF, 0x5A, 0xFF, 0xDA, 0xFF,
    0x56, 0xFF, 0xDB, 0xFF, 0x52, 0xFF, 0xDD, 0xFF,
    0x4E, 0xFF, 0xDE, 0xFF, 0x4A, 0xFF, 0xE0, 0xFF,
    0x46, 0xFF, 0xE2, 0xFF, 0x43, 0xFF, 0xE4, 0xFF,
    0x3F, 0xFF, 0xE6, 0xFF, 0x3B, 0xFF, 0xE8, 0xFF,
    0x38, 0xFF, 0xEA, 0xFF, 0x34, 0xFF, 0xED, 0xFF,
    0x31, 0xFF, 0xEF, 0xFF, 0x2E, 0xFF, 0xF2, 0xFF,
    0x2A, 0xFF, 0xF4, 0xFF, 0x27, 0xFF, 0xF7, 0xFF,
    0x24, 0xFF, 0xFA, 0xFF, 0x21, 0xFF, 0xFD, 0xFF,
    0x1E, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x01, 0x01, 0x02, 0x02, 0x02, 0x03, 0x03,
    0x03, 0x04, 0x04, 0x04, 0x05, 0x05, 0x05, 0x06,
    0x06, 0x06, 0x06, 0x07, 0x07, 0x07, 0x08, 0x08,
    0x08, 0x09, 0x09, 0x09, 0x09, 0x0A, 0x0A, 0x0A,
    0x0B, 0x0B, 0x0B, 0x0C, 0x0C, 0x0C, 0x0C, 0x0D,
    0x0D, 0x0D, 0x0E, 0x0E, 0x0E, 0x0E, 0x0F, 0x0F,
    0x0F, 0x0F, 0x10, 0x10, 0x10, 0x11, 0x11, 0x11,
    0x11, 0x12, 0x12, 0x12, 0x12, 0x13, 0x13, 0x13,
    0x13, 0x14, 0x14, 0x14, 0x14, 0x15, 0x15, 0x15,
    0x15, 0x16, 0x16, 0x16, 0x16, 0x16, 0x17, 0x17,
    0x17, 0x17, 0x18, 0x18, 0x18, 0x18, 0x18, 0x19,
    0x19, 0x19, 0x19, 0x1A, 0x1A, 0x1A, 0x1A, 0x1A,
    0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1C, 0x1C,
    0x1C, 0x1C, 0x1C, 0x1D, 0x1D, 0x1D, 0x1D, 0x1D,
    0x1D, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1F, 0x1F,
    0x1F, 0x1F, 0x1F, 0x1F, 0x00, 0x06, 0x0C, 0x12,
    0x19, 0x1F, 0x25, 0x2B, 0x31, 0x38, 0x3E, 0x44,
    0x4A, 0x50, 0x56, 0x5C, 0x61, 0x67, 0x6D, 0x73,
    0x78, 0x7E, 0x83, 0x88, 0x8E, 0x93, 0x98, 0x9D,
    0xA2, 0xA7, 0xAB, 0xB0, 0xB5, 0xB9, 0xBD, 0xC1,
    0xC5, 0xC9, 0xCD, 0xD1, 0xD4, 0xD8, 0xDB, 0xDE,
    0xE1, 0xE4, 0xE7, 0xEA, 0xEC, 0xEE, 0xF1, 0xF3,
    0xF4, 0xF6, 0xF8, 0xF9, 0xFB, 0xFC, 0xFD, 0xFE,
    0xFE, 0xFF, 0xFF, 0xFF, 0xA0, 0x80, 0x94, 0x06,
    0xA0, 0x80, 0x95, 0x06, 0x00, 0x00, 0x00, 0x00,
    0x0C, 0x22, 0x16, 0xA1, 0x2C, 0x32, 0x7C, 0x65,
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0xC0, 0xFF,
    0x0D, 0x00, 0xC1, 0xFF, 0x19, 0x00, 0xC5, 0xFF,
    0x24, 0x00, 0xCB, 0xFF, 0x2E, 0x00, 0xD3, 0xFF,
    0x36, 0x00, 0xDC, 0xFF, 0x3C, 0x00, 0xE7, 0xFF,
    0x3F, 0x00, 0xF3, 0xFF, 0x40, 0x00, 0x00, 0x00,
    0x3F, 0x00, 0x0C, 0x00, 0x3C, 0x00, 0x18, 0x00,
    0x36, 0x00, 0x23, 0x00, 0x2E, 0x00, 0x2D, 0x00,
    0x24, 0x00, 0x35, 0x00, 0x19, 0x00, 0x3B, 0x00,
    0x0D, 0x00, 0x3E, 0x00, 0x01, 0x00, 0x3F, 0x00,
    0xF4, 0xFF, 0x3E, 0x00, 0xE8, 0xFF, 0x3B, 0x00,
    0xDD, 0xFF, 0x35, 0x00, 0xD4, 0xFF, 0x2D, 0x00,
    0xCC, 0xFF, 0x23, 0x00, 0xC6, 0xFF, 0x18, 0x00,
    0xC2, 0xFF, 0x0C, 0x00, 0xC1, 0xFF, 0x00, 0x00,
    0xC2, 0xFF, 0xF3, 0xFF, 0xC6, 0xFF, 0xE7, 0xFF,
    0xCC, 0xFF, 0xDC, 0xFF, 0xD4, 0xFF, 0xD3, 0xFF,
    0xDD, 0xFF, 0xCB, 0xFF, 0xE8, 0xFF, 0xC5, 0xFF,
    0xF4, 0xFF, 0xC1, 0xFF,
};
asm(".globl D_8009BC0A\n.set D_8009BC0A, D_8009BC08 + 2\n.globl D_8009BF28\n.set D_8009BF28, D_8009BC08 + 800\n.globl D_8009C01C\n.set D_8009C01C, D_8009BC08 + 1044\n.globl D_8009C09C\n.set D_8009C09C, D_8009BC08 + 1172\n.globl D_8009C0DC\n.set D_8009C0DC, D_8009BC08 + 1236\n.globl D_8009C0E8\n.set D_8009C0E8, D_8009BC08 + 1248\n.globl D_8009C0F4\n.set D_8009C0F4, D_8009BC08 + 1260\n.globl D_8009C11C\n.set D_8009C11C, D_8009BC08 + 1300\n");
