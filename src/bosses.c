#include "common.h"
#include "Game/anim_frame_events.h"
#include "Game/asset_ids.h"
#include "functions.h"
#include "Game/entity_events.h"
#include "Game/callback_slot.h"
#include "Game/fsm_dispatch.h"
#include "Game/enemy_entities.h"
#include "globals.h"
#include "Game/boss_entities.h"
#include "Game/spracc_records.h"
extern void SetAnimationTargetFrameIndex(Entity *e, s32 id);
extern void SetAnimationFrameCallback(Entity *e, u32 packed);
extern void EntitySetRenderFlags(Entity *e, u32 flags);
extern void SetEntitySpriteId(Entity *e, u32 spriteId, s32 flags);
typedef struct { s16 x, y; } ParticlePosition;
#ifdef TARGET_PC
/* The port takes the PSX argument register as a packed word. */
#define PARTICLE_POSITION(p) ((u16)(p).x | ((u32)(p).y << 16))
extern Entity *InitParticleEntity(Entity *mem, u32 spriteId, u32 packedXY, u8 facing, s32 scaleRender, s32 arg5, s32 arg6);
#else
#define PARTICLE_POSITION(p) (p)
extern Entity *InitParticleEntity(Entity *mem, u32 spriteId, ParticlePosition pos, u8 facing, s32 scaleRender, s32 arg5, s32 arg6);
#endif
extern void SetEntityFacingDirection(Entity *e, s32 dir);
extern void SetAnimationLoopFrame(Entity *e, u32 frame);
extern void SetAnimationSpriteCallback(Entity *e, u32 spriteId);
extern void SetAnimationFrameIndex(Entity *e, s32 frame);

/* Both receivers use the event slot at +8. Unlike GS_NOTIFY_DISPATCH,
 * an empty slot skips just this notification, not the rest of removal. */
#define JUMP_NOTIFY(receiver, event, argReg, fnReg) do {                       \
    Entity *dst = (Entity *)(receiver);                                       \
    FSM_REG(GsNotifyCB, fn, "$8");                                            \
    FSM_REG(GsNotifyCB, ft, fnReg);                                           \
    FSM_REG(s32, slotArg, argReg);                                            \
    s32 adj, lo, wide;                                                        \
    s16 t, s, m = ((s16 *)&dst->eventMarker)[1];                              \
    if (m) {                                                                  \
        t = m;                                                                \
        FSM_RELAY(s, t);                                                      \
        if (m > 0) {                                                          \
            GsNotifySlot *base =                                              \
                *(GsNotifySlot **)((u8 *)dst + *(s16 *)&dst->eventCallback);  \
            slotArg = base[m - 1].arg;                                        \
            ft = base[m - 1].fn;                                              \
            FSM_RELAY(fn, ft);                                                \
            wide = slotArg;                                                   \
        } else {                                                              \
            fn = (GsNotifyCB)dst->eventCallback;                              \
        }                                                                     \
        lo = *(s16 *)&dst->eventMarker;                                       \
        adj = s > 0 ? (s16)wide + lo : lo;                                    \
        fn((u8 *)dst + adj, event, 0, e);                                     \
    }                                                                         \
} while (0)
#undef JUMP_NOTIFY
#undef PARTICLE_POSITION

void SetEntityFacingDirection(Entity *e, s32 dir);

INCLUDE_ASM("build/cxx", InitBackgroundParticleEmitter); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", ParticleEmitterTickCallback); /* src/cxx/monkey_mage.cc */

s32 EntitySetReadyFlag(BackgroundSparkleEntity *e, u16 mode) {
    if (mode == EVT_ANIM_END) {
        e->contactFlag = 1;
    }
    return 0;
}

INCLUDE_ASM("build/cxx", InitBackgroundSparkleEntity); /* src/cxx/mage_parts.cc */

/* Per-tick fade-in/fade-out animator for background sparkle effects.
 * Counts down revealTimer from its initial value, and uses it to drive a
 * triangle-wave R/G tint on the sprite context: brightness ramps up from
 * 0x40 to 0x150 over the first 11 ticks, then back down. Blue stays
 * pegged at 0x40 to give the sparkle a warm white-yellow tone. When
 * revealTimer hits 0 the fade stops being touched and EntityUpdateCallback
 * is called bare so the sparkle is just rendered statically.
 *
 * SHELVED (1030-byte diff, structurally complete): body matches with
 *     u8 t;
 *     if (e->revealTimer != 0) {
 *         s32 fade = (s32)e->revealTimer - 1;
 *         t = fade;                                      // forces move v0,v1
 *         e->revealTimer = t;
 *         if (t < 0xB) {
 *             brightness = fade << 4;
 *         } else {
 *             brightness = (0x14 - fade) << 4;
 *         }
 *         brightness += 0x40;
 *         u8 *color = e->sprite.base.spriteContext;
 *         color[0x34] = brightness;
 *         color[0x35] = brightness;
 *         color[0x36] = 0x40;
 *     }
 *     EntityUpdateCallback((Entity *)e);
 * but cc1 cross-jumps the if/else arms: it places the simple then-arm's
 * `sll fade<<4` in the bnez delay slot and merges both arms into the
 * fall-through common-code path, eliminating the `j L134` that TARGET
 * keeps. Inline-asm barriers in either arm only partially help (swaps
 * arm order, still removes the j). No clean C-level idiom defeats cc1's
 * tail-merge for this specific shape. */
/* BackgroundSparkleFadeTickCallback @ 0x800470F4 — ramps the sparkle's RGB
 * tint (prim +0x34/+0x35) up then down as the 0x101 countdown decrements
 * (level = counter*16 while counter&0xFF < 0xB, else (0x14-counter)*16; +0x40
 * bias, blue +0x36 pinned 0x40), then runs EntityUpdateCallback. Body verified,
 * but cc1 reorders the e[0x101] store into a branch delay slot and inverts the
 * branch sense, and the ROM keeps a redundant `move v0,v1` copy of the stored
 * value — scheduling/coloring wall (permuter territory). Shelved. */
INCLUDE_ASM("build/cxx", BackgroundSparkleFadeTickCallback); /* src/cxx/mage_parts.cc */

s32 BackgroundSparkleContactEventHandler(BackgroundSparkleEntity *sparkle, u32 ev) {
    if ((ev & 0xFFFF) == EVT_ANIM_END) {
        if (sparkle->contactFlag != 0) {
            BackgroundSparkleChildContext *child = sparkle->sprite.base.spriteContext;
            child->activeFlag = 0;
            SetAnimationTargetFrameIndex((Entity *)sparkle, sparkle->sprite.currentFrame);
            EntitySetRenderFlags((Entity *)sparkle, 0);
        }
    }
    return 0;
}

void InitBackgroundSparkleRevealState(BackgroundSparkleEntity *e) {
    e->contactFlag = 1;
    SetAnimationTargetFrameIndex((Entity *)e, -1);
    SetAnimationFrameCallback((Entity *)e, FE_GOTO_START_LOOP);
}

void SetEntityAnimationState(BackgroundSparkleEntity *sparkle) {
    BackgroundSparkleChildContext *child = sparkle->sprite.base.spriteContext;
    child->activeFlag = 1;
    sparkle->contactFlag = 0;
    EntitySetRenderFlags((Entity *)sparkle, 1);
    SetAnimationLoopFrame((Entity *)sparkle, FE_START_LOOP);
    SetAnimationSpriteCallback((Entity *)sparkle, FE_GOTO_START_LOOP);
    SetAnimationFrameIndex((Entity *)sparkle, 0);
}

void StartBackgroundSparkleFade(BackgroundSparkleEntity *e) {
    e->revealTimer = 0x14;
}
u32 D_800A5B58[2] asm("D_800A5B58") = {0x32444E45, 0x00000000};

extern void *g_pBlbHeapBase;
extern void *BOSS_ENTITY_VTABLE asm("D_800112E8");
extern void *BOSS_AUX_ENTITY_VTABLE asm("D_80011328");
extern void *MONKEY_MAGE_AUX_VTABLE asm("D_80011348");
extern void *BOSS_PARTICLE_SPAWN_VTABLE asm("D_80011368");
extern u8 BOSS_SPU_CLEANUP_VTABLE[] asm("D_80011388");
extern u8 BOSS_SPU_STOP_PRE_VTABLE[] asm("D_800112C8");
extern void *KLOGG_BOSS_VTABLE asm("D_80011268");
extern void *JOE_HEAD_JOE_BOSS_VTABLE asm("D_80011288");
extern void *MONKEY_MAGE_SIMPLE_ALLOC_VTABLE asm("D_800113A8");

extern s32 MonkeyMageEventHandler(Entity *e, u32 event, u32 arg2, u32 arg3);
extern s32 ShrineyGuardBossEventHandler(Entity *e, u32 event, u32 arg2, u32 arg3);
extern s32 JoeHeadJoeAttackEventHandler(Entity *e, u32 event, u32 arg2, u32 arg3);
extern void JoeHeadJoeUpdateWithCollisionCheck(Entity *e);
extern void JoeHeadJoeSetIdleState(Entity *e);
extern void EnemyUpdateWithCollisionAndDeath(Entity *e);
extern void MonkeyMageTickCallback(Entity *e);
extern s32 ShrineyGuardAttackEventHandler(Entity *e, u32 event, u32 arg2, u32 arg3);
extern s32 GlennYntisDamageEventHandler(Entity *e, u32 event, u32 arg2, u32 arg3);
extern s32 GlennYntisEventHandler(Entity *e, u32 event, u32 arg2, u32 arg3);
extern u32  PlayEntityPositionSound(Entity *e, u32 soundId);
extern void EntitySetCallback(Entity *e, u32 marker, EntityCallback fn);
extern void JoeHeadJoeMoveAndCheckAttack(Entity *e);
extern void ShrineyGuardMoveCallback(Entity *e);
extern void EntityTickWithTimer(Entity *e);
extern void MonkeyMageLightningState_Light(Entity *e);
extern void EntityTickWithReadyCheck(Entity *e);
extern s32 MonkeyMageLightningEventHandlerWithCounter();
extern void MonkeyMageLightningState_Attack(Entity *e);
extern void MonkeyMageLightningState_AttackWait(Entity *e);
extern void KloggMoveToTargetPosition(Entity *e);
extern void KloggSpawnProjectilesCallback(Entity *e);
extern s32 KloggDeathEventHandler(Entity *e, u32 event, u32 arg2, u32 arg3);
extern void MonkeyMageDeathCallback(u8 *e);
void KloggDeathCallback(u8 *e);
void GlennYntisSetPhaseFromHP();
extern s32 KloggEventHandler(Entity *e, u32 event, u32 arg2, u32 arg3);
extern void EntitySetState(Entity *e, u32 marker, EntityCallback fn);
extern void GlennYntisSelectRandomAnimState(SpriteEntity *e);
extern void GlennYntisState_Idle(Entity *e);
extern s32 GlennYntisAttackEventHandler(Entity *e, u32 event, u32 arg2, u32 arg3);
extern void MonkeyMageState_Idle(Entity *e);
extern void CollectibleTickCallback(Entity *e);
extern void UpdateEntitySoundPanning(Entity *e, u32 sound);
extern Entity *CreateFadeOverlayEntity(Entity *e);
extern void AddToZOrderList(GameState *gs, Entity *entity);
extern PlayerState *PLAYER_STATE_DATA asm("D_800A597C");

/* gp_rel sdata: strong initialized defs live in the address-ordered block at the
 * end of this file (sdata-under-split Phase 4). These are forward declarations. */
extern u32   MONKEY_MAGE_LIGHTNING_HIT_STATE_MARKER asm("D_800A5B68");
extern EntityCallback MONKEY_MAGE_LIGHTNING_HIT_STATE_CALLBACK asm("D_800A5B6C");
extern u32   HAZARD_TIMER_EXPIRED_STATE_MARKER asm("D_800A5B98");
extern EntityCallback HAZARD_TIMER_EXPIRED_STATE_CALLBACK asm("D_800A5B9C");
extern u32   HAZARD_STOP_SOUND_STATE_MARKER asm("D_800A5BC0");
extern EntityCallback HAZARD_STOP_SOUND_STATE_CALLBACK asm("D_800A5BC4");
extern u32   HAZARD_IDLE_WITH_SOUND_STATE_MARKER asm("D_800A5BC8");
extern EntityCallback HAZARD_IDLE_WITH_SOUND_STATE_CALLBACK asm("D_800A5BCC");
extern u32   GLENN_YNTIS_ANIM_B_STATE_MARKER asm("D_800A5BD0");
extern EntityCallback GLENN_YNTIS_ANIM_B_STATE_CALLBACK asm("D_800A5BD4");
extern u32   GLENN_YNTIS_ANIM_IDLE_STATE_MARKER asm("D_800A5BD8");
extern EntityCallback GLENN_YNTIS_ANIM_IDLE_STATE_CALLBACK asm("D_800A5BDC");
extern u32   GLENN_YNTIS_ANIM_C_STATE_MARKER asm("D_800A5BE0");
extern EntityCallback GLENN_YNTIS_ANIM_C_STATE_CALLBACK asm("D_800A5BE4");
extern u32   SHRINEY_GUARD_IDLE_TIMEOUT_STATE_MARKER asm("D_800A5BF0");
extern EntityCallback SHRINEY_GUARD_IDLE_TIMEOUT_STATE_CALLBACK asm("D_800A5BF4");
extern u32   SHRINEY_GUARD_REPEAT_ATTACK_STATE_MARKER asm("D_800A5C10");
extern EntityCallback SHRINEY_GUARD_REPEAT_ATTACK_STATE_CALLBACK asm("D_800A5C14");
extern u32   SHRINEY_GUARD_FINISH_ATTACK_STATE_MARKER asm("D_800A5C18");
extern EntityCallback SHRINEY_GUARD_FINISH_ATTACK_STATE_CALLBACK asm("D_800A5C1C");
extern u32   JOE_HEAD_JOE_ATTACK_TIMEOUT_STATE_MARKER asm("D_800A5C20");
extern EntityCallback JOE_HEAD_JOE_ATTACK_TIMEOUT_STATE_CALLBACK asm("D_800A5C24");

INCLUDE_ASM("build/cxx", InitMonkeyMageLightningEntity); /* src/cxx/mage_parts.cc */

/* Standard entity tick + ready-flag check: when +0x101 is set, notify the
 * GameState event FSM (EVT_GAME_NOTIFY, arg 0, srcEntity=e). S-reg
 * dispatch family (slot pair $s0/$s1, fn $t0, self $s2). */
void EntityTickWithReadyCheck(Entity *e) {
    GS_NOTIFY_DECLS_S(Entity *);

    self = e;
    EntityUpdateCallback(self);
    if (*((u8 *)self + 0x101) != 0) {
        GS_NOTIFY_DISPATCH(0, self);
    }
}

INCLUDE_ASM("build/cxx", EntityTickWithTimer); /* src/cxx/bosses.cc */

INCLUDE_ASM("build/cxx", MonkeyMageLightningLightTickCallback); /* src/cxx/mage_bolt_light.cc */

s32 MonkeyMageLightningEventHandler(MonkeyMageLightningEntity *e, u32 event, u32 arg2, u32 arg3) {
    s32 maskedEvent = event & 0xFFFF;
    if (maskedEvent == 0x1001) goto event_1001;
    if (maskedEvent >= 0x1002) goto high_event;
    if (maskedEvent == 1) goto event_1;
    goto out;
high_event:
    if (maskedEvent == 0x1016) goto event_1016;
    goto out;
event_1001:
    EntitySetState((Entity *)e, MONKEY_MAGE_LIGHTNING_HIT_STATE_MARKER, MONKEY_MAGE_LIGHTNING_HIT_STATE_CALLBACK);
    goto out;
event_1016:
    e->readyFlag = 1;
    goto out;
event_1:
    if (arg2 == FE_INVULNERABLE) goto direction_one;
    if (arg2 != FE_VULNERABLE) goto out;
    e->isInvulnerable = 0;
    goto out;
direction_one:
    e->isInvulnerable = 1;
out:
    return 0;
}

s32 MonkeyMageLightningEventHandlerWithComplete(MonkeyMageLightningEntity *e, u32 event, u32 arg2, u32 arg3) {
    MonkeyMageLightningEntity *entity = e;
    u32 savedEvent = event;
    if ((savedEvent & 0xFFFF) == 0x1001) goto event_1001;
    if ((s32)(savedEvent & 0xFFFF) >= 0x1002) goto high_event;
    if ((savedEvent & 0xFFFF) == 1) goto event_1;
    goto check_complete;
high_event:
    if ((savedEvent & 0xFFFF) == 0x1016) goto event_1016;
    goto check_complete;
event_1001:
    EntitySetState((Entity *)entity, MONKEY_MAGE_LIGHTNING_HIT_STATE_MARKER, MONKEY_MAGE_LIGHTNING_HIT_STATE_CALLBACK);
    goto check_complete;
event_1016:
    entity->readyFlag = 1;
    goto reset_masked;
event_1:
    if (arg2 == FE_INVULNERABLE) goto direction_one;
    if (arg2 != FE_VULNERABLE) {
        goto check_complete;
    }
    entity->isInvulnerable = 0;
    goto check_complete;
direction_one:
    entity->isInvulnerable = 1;
reset_masked:
check_complete:
    if ((savedEvent & 0xFFFF) == 2) {
        EntityProcessCallbackQueue((Entity *)entity);
    }
    return 0;
}

INCLUDE_ASM("build/cxx", MonkeyMageLightningEventHandlerWithCounter); /* src/cxx/monkey_mage.cc */

void MonkeyMageLightningState_Idle(Entity *e) {
    TripadSlot slot;
    s16 m1;
    void (*fn)();

    do {} while (0);
    fn = EntityTickWithReadyCheck;
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->tickMarker = slot.s;
    fn = (void (*)())MonkeyMageLightningEventHandlerWithCounter;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->eventMarker = slot.s;
    SetEntitySpriteId(e, SPR_BOSS_WIZARD_IDLE_LIGHTNING_01, 1);
    fn = MonkeyMageLightningState_Attack;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    { SpriteEntity *se = (SpriteEntity *)e; *(CallbackSlot *)&se->queuedStateMarker = slot.s; }
}

void MonkeyMageLightningState_Attack(Entity *e) {
    SpriteEntity *se = (SpriteEntity *)e;
    TripadSlot slot;
    s16 m1;
    void (*fn)();

    do {} while (0);
    fn = EntityTickWithReadyCheck;
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->tickMarker = slot.s;
    fn = (void (*)())MonkeyMageLightningEventHandlerWithComplete;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->eventMarker = slot.s;
    SetEntitySpriteId(e, 0x10057441, 1);
    fn = MonkeyMageLightningState_AttackWait;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&se->queuedStateMarker = slot.s;
}

INCLUDE_ASM("build/cxx", MonkeyMageLightningState_AttackWait); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageLightningState_Light); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageLightningState_AttackResume); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageLightningState_Hit); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", InitMonkeyMageBoss); /* src/cxx/boss_make.cc */

INCLUDE_ASM("build/cxx", MonkeyMageTickCallback); /* src/cxx/monkey_mage.cc */

void EntityTickWithShortTimer(Entity *e) {
    BossTimedSpriteEntity *entity = (BossTimedSpriteEntity *)e;
    if (entity->shortTimer != 0) {
        entity->shortTimer -= 1;
        if (entity->shortTimer == 0) {
            EntityProcessCallbackQueue(e);
        }
    }
    EntityUpdateCallback(e);
}

INCLUDE_ASM("build/cxx", MonkeyMageEventHandler); /* src/cxx/bosses.cc */

s32 MonkeyMageEventHandlerWithComplete(Entity *e, u32 event, u32 arg2, u32 arg3) {
    s32 result;
    u32 maskedEvent = event & 0xFFFF;
    result = MonkeyMageEventHandler(e, maskedEvent, arg2, arg3);
    if (maskedEvent == 2) {
        EntityProcessCallbackQueue(e);
    }
    return result;
}

s32 MonkeyMageIdleEventHandler(MonkeyMageEntity *e, u32 event, u32 arg2, u32 arg3) {
    s32 result;
    u8 timer;
    u32 maskedEvent = event & 0xFFFF;
    result = MonkeyMageEventHandler((Entity *)e, maskedEvent, arg2, arg3);
    if (maskedEvent == 2) {
        e->isInvulnerable = 1;
        timer = e->idleLoopsRemaining - 1;
        e->idleLoopsRemaining = timer;
        if (timer == 0) {
            EntityProcessCallbackQueue((Entity *)e);
        } else if (timer == 1) {
            e->bubbleEntity[0x101] = 0x14;
        }
    }
    return result;
}

/* Single-step waypoint follower. While there are still entries left,
 * copies the current path[idx].x/.y into the entity's worldX/worldY
 * (+0x68/+0x6A) and bumps the counter. Once the counter hits the total
 * waypoint count, dispatches to the queued state via
 * EntityProcessCallbackQueue (which is what wakes up the entity's
 * pending FSM event, typically "arrived at destination").
 *
 * Match notes: cc1 re-reads e->nextWaypointIndex *three* times — once
 * for the bounds check / first index, once between the +0x68 and +0x6A
 * stores, and once for the increment-and-store. Writing it that way
 * in C is the only thing that lines up the lbu/sll/addu sequence. */
void EntityFollowPathTick(FollowPathEntity *e) {
    if (e->nextWaypointIndex >= e->waypointCount) {
        EntityProcessCallbackQueue((Entity *)e);
        return;
    }
    e->sprite.base.worldX = e->path[e->nextWaypointIndex * 2 + 0];
    e->sprite.base.worldY = e->path[e->nextWaypointIndex * 2 + 1];
    e->nextWaypointIndex = e->nextWaypointIndex + 1;
}

INCLUDE_ASM("build/cxx", MonkeyMageState_Idle); /* src/cxx/monkey_mage.cc */

void EntityStopSound(BossVoice144Entity *e) {
    StopSPUVoice(e->voiceHandle);
    e->voiceHandle = -1;
}

/* MonkeyMageState_HitRecover — queued by MonkeyMageState_Hit once the
 * SQ_BOSS_WIZARD_HIT_01 animation ends. Puts the invulnerability bubble
 * (e2, linked at +0x134, sprite SQ_BOSS_WIZARD_INVULNERABLE_BUBBLE) back up:
 * visible, looping START_LOOP..GOTO_START_LOOP from frame 0. The boss (e1)
 * then returns to idle at anim frame 8 with +0x111 = 2. */
void MonkeyMageState_HitRecover(Entity *e1) {
    SpriteEntity *e2 = *(SpriteEntity **)((u8 *)e1 + 0x134);

    ((SpriteRenderContextRef *)e2->base.spriteContext)->activeFlag = 1;
    ((u8 *)e2)[0x100] = 0;
    EntitySetRenderFlags((Entity *)e2, 1);
    SetAnimationLoopFrame((Entity *)e2, FE_START_LOOP);
    SetAnimationSpriteCallback((Entity *)e2, FE_GOTO_START_LOOP);
    SetAnimationFrameIndex((Entity *)e2, 0);
    MonkeyMageState_Idle(e1);
    ((u8 *)e1)[0x111] = 2;
    SetAnimationFrameIndex(e1, 8);
}

INCLUDE_ASM("build/cxx", MonkeyMageState_Attack); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageState_Hit); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageState_Die); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageState_DeathWait); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageState_FallBack); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", MonkeyMageState_FallFront); /* src/cxx/monkey_mage.cc */

void MonkeyMageState_DeathEnd(u8 *e_raw) {
    Entity *entity = (Entity *)e_raw;
    PaddedSlotPair slot;
    s16 m1;
    void (*fn)();

    g_pGameState->direct_level_load = e_raw[0x140];
    ((SpriteRenderContextRef *)entity->spriteContext)->activeFlag = 0;
    SetAnimationActive(entity, 0);

    fn = MonkeyMageTickCallback;
    do {} while (0);
    m1 = -1;
    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = m1;
    slot.s[0].fn = fn;
    *(CallbackSlot *)&entity->tickMarker = slot.s[0];

    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = 0;
    slot.s[0].fn = NULL;
    *(CallbackSlot *)&entity->renderMarker = slot.s[0];

    e_raw[0x106] = 1;
}

INCLUDE_ASM("build/cxx", EntitySwapChildPointer); /* src/cxx/monkey_mage.cc */

INCLUDE_ASM("build/cxx", InitBonusItemEntity); /* src/cxx/boss_make.cc */

INCLUDE_ASM("build/cxx", BossHPBarTickCallback); /* src/cxx/boss_make.cc */

INCLUDE_ASM("build/cxx", InitGlennYntisBoss); /* src/cxx/boss_make.cc */

/* Destructor referenced from boss vtables. Three-phase teardown:
 *   1. Swap collisionVtable to BOSS_SPU_STOP_PRE_VTABLE (D_800112C8) so the
 *      SPU callback (if any) sees the "stopping" vtable, then call
 *      StopSPUVoice with the handle at +0x118.
 *   2. Clear voiceHandle to -1, swap collisionVtable to
 *      BOSS_SPU_CLEANUP_VTABLE (D_80011388), then DestroyEntityAndFreeMemory.
 *   3. If flags bit 0 set, return the BLB-heap allocation.
 *
 * Both vtable writes target the same +0x18 field (collisionVtable); the
 * intermediate D_800112C8 swap is the boss-specific quirk that distinguishes
 * this from playdtor's single-vtable destructor.
 *
 * Match recipe: the lw of voiceHandle MUST be on the line BEFORE the
 * lui/addiu for D_800112C8 because cc1 schedules it into the StopSPUVoice
 * call's delay slot. Likewise the -1 store at +0x118 is folded into the
 * second vtable lui's delay slot. Writing the function as a flat sequence
 * (no temps) produces this. */
void EntityDestructor_WithSPUVoiceStopAndClear(BossWithSpuVoiceEntity *e, u32 flags) {
    e->sprite.base.collisionVtable = BOSS_SPU_STOP_PRE_VTABLE;
    StopSPUVoice(e->voiceHandle);
    e->voiceHandle = -1;
    e->sprite.base.collisionVtable = BOSS_SPU_CLEANUP_VTABLE;
    DestroyEntityAndFreeMemory(&e->sprite, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

void Hazard_TickWithBehaviorTransition(Entity *e) {
    GlennYntisHazardEntity *entity = (GlennYntisHazardEntity *)e;
    CollectibleTickCallback(e);
    if (entity->behaviorTimer != 0) {
        entity->behaviorTimer -= 1;
        if (entity->behaviorTimer == 0) {
            EntitySetState(e, HAZARD_TIMER_EXPIRED_STATE_MARKER,
                           HAZARD_TIMER_EXPIRED_STATE_CALLBACK);
        }
    }
}

INCLUDE_ASM("build/cxx", GlennYntisEventHandler); /* src/cxx/boss_states.cc */

INCLUDE_ASM("build/cxx", GlennYntisDamageEventHandler); /* src/cxx/glenn_events.cc */

INCLUDE_ASM("build/cxx", GlennYntisAttackEventHandler); /* src/cxx/glenn_events.cc */

INCLUDE_ASM("build/cxx", GlennYntisDeathEventHandler); /* src/cxx/boss_make.cc */

/* GlennYntisState_Idle — boss idle (SQ_BOSS_YNT_IDLE_1) with looping voice.
 * Spawns a positional voice (id 0x7A318245), stashes its handle at +0x118
 * so HazardStopSound can release it later, primes the behaviour timer at
 * +0x114 to 0x12C (300 frames), installs the Glenn-Yntis event handler and
 * the Hazard tick (which decrements the timer and dispatches to
 * HAZARD_TIMER_EXPIRED_STATE), sets the active sprite (0x8068815C), and
 * queues the HAZARD_STOP_SOUND_STATE on the regular queued-state slot. */
void GlennYntisState_Idle(Entity *e) {
    GlennYntisHazardEntity *hz = (GlennYntisHazardEntity *)e;
    PadSlot slot;
    s16 m1;
    void (*fn)();

    hz->voiceHandle = PlayEntityPositionSound(e, FX_BOSS_YNT_IDLE_01);
    hz->behaviorTimer = 0x12C;
    do {} while (0);
    fn = (void (*)())GlennYntisEventHandler;
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->eventMarker = slot.s;
    fn = Hazard_TickWithBehaviorTransition;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->tickMarker = slot.s;
    SetEntitySpriteId(e, SPR_YNT_IDLE_1, 1);
    EntitySetCallback(e, HAZARD_STOP_SOUND_STATE_MARKER,
                      HAZARD_STOP_SOUND_STATE_CALLBACK);
}

void HazardStopSound(GlennYntisHazardEntity *e) {
    StopSPUVoice(e->voiceHandle);
    e->voiceHandle = -1;
}

void GlennYntisState_Aggro(Entity *e) {
    SpriteEntity *se = (SpriteEntity *)e;
    PadSlot slot;
    s16 m1;
    void (*fn)();

    do {} while (0);
    fn = (void (*)())GlennYntisDamageEventHandler;
    do {} while (0);
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->eventMarker = slot.s;
    fn = CollectibleTickCallback;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->tickMarker = slot.s;
    SetEntitySpriteId(e, 0xC8F90114, 1);
    SetAnimationLoopFrame(e, FE_START_LOOP);
    SetAnimationSpriteCallback(e, FE_GOTO_START_LOOP);
    SetAnimationFrameIndex(e, 0);
    ((u8 *)e)[0x111] = 3;
    do {} while (0);
    fn = GlennYntisSetPhaseFromHP;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&se->queuedStateMarker = slot.s;
}

void GlennYntisState_Hit1(Entity *e) {
    GlennYntisHazardEntity *hz = (GlennYntisHazardEntity *)e;
    PadSlot slot;
    s16 m1;
    void (*fn)();

    hz->voiceHandle = PlayEntityPositionSound(e, FX_BOSS_YNT_IDLE_02);
    do {} while (0);
    fn = (void (*)())GlennYntisAttackEventHandler;
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->eventMarker = slot.s;
    fn = CollectibleTickCallback;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->tickMarker = slot.s;
    SetEntitySpriteId(e, SPR_YNT_HIT_1, 1);
    ((u8 *)e)[0x111] = 0;
    ((u8 *)e)[0x112] = 0;
    do {} while (0);
    fn = GlennYntisState_Idle;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    { SpriteEntity *se = (SpriteEntity *)e; *(CallbackSlot *)&se->queuedStateMarker = slot.s; }
    EntitySetCallback(e, HAZARD_IDLE_WITH_SOUND_STATE_MARKER,
                      HAZARD_IDLE_WITH_SOUND_STATE_CALLBACK);
}

void HazardStopSoundAlt(GlennYntisHazardEntity *e) {
    StopSPUVoice(e->voiceHandle);
    e->voiceHandle = -1;
}

/* GlennYntis second hit reaction (SQ_BOSS_YNT_HIT_2): installs the attack
 * event handler on +0x08, CollectibleTickCallback on the tick slot, sets
 * the active sprite (0x407801DC), clears the attack-counter and phase
 * timer (+0x111/+0x112), then queues GlennYntisSetPhaseFromHP on the
 * queued-state slot. */
void GlennYntisState_Hit2(Entity *e) {
    SpriteEntity *se = (SpriteEntity *)e;
    PadSlot slot;
    s16 m1;
    void (*fn)();

    do {} while (0);
    fn = (void (*)())GlennYntisAttackEventHandler;
    do {} while (0);
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->eventMarker = slot.s;
    fn = CollectibleTickCallback;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->tickMarker = slot.s;
    SetEntitySpriteId(e, SPR_YNT_HIT_2, 1);
    ((u8 *)e)[0x111] = 0;
    ((u8 *)e)[0x112] = 0;
    do {} while (0);
    fn = GlennYntisSetPhaseFromHP;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&se->queuedStateMarker = slot.s;
}

/* Re-arms a boss-state countdown (+0x112 = idleTimeout) to (5 - boss_hp)
 * frames, picks a fresh idle animation via GlennYntisSelectRandomAnimState,
 * then installs GlennYntisState_Idle on the queued-state slot
 * (sprite.queuedStateMarker @ +0x98). Used when a phase transition starts. */
void GlennYntisSetPhaseFromHP(ShrineyGuardEntity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();

    e->idleTimeout = 5 - PLAYER_STATE_DATA->boss_hp;
    GlennYntisSelectRandomAnimState((SpriteEntity *)e);
    fn = GlennYntisState_Idle;
    do {} while (0);
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.queuedStateMarker = slot.s;
}

void HazardSelectRandomBehavior(ShrineyGuardEntity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();
    e->idleTimeout = 0;
    GlennYntisSelectRandomAnimState((SpriteEntity *)e);
    fn = GlennYntisState_Idle;
    do {} while (0);
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.queuedStateMarker = slot.s;
}

/* GlennYntisSelectRandomAnimState — rolls rand() & 7 and dispatches to
 * one of three anim sub-states via EntitySetState (so the next-frame
 * processor consumes it). Distribution: r in [0,3) → AnimStateB,
 * r in [3,6) → IdleAnimState, r in [6,8) → AnimStateC. Then queues
 * GlennYntisState_Idle on the queued-state slot to re-emit the
 * sound-effect on the following tick. */
void GlennYntisSelectRandomAnimState(SpriteEntity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();
    u32 r;
    u32 marker;
    EntityCallback cb;

    r = rand() & 7;
    if (r < 3) {
        marker = GLENN_YNTIS_ANIM_B_STATE_MARKER;
        cb = GLENN_YNTIS_ANIM_B_STATE_CALLBACK;
    } else if (r < 6) {
        marker = GLENN_YNTIS_ANIM_IDLE_STATE_MARKER;
        cb = GLENN_YNTIS_ANIM_IDLE_STATE_CALLBACK;
    } else {
        marker = GLENN_YNTIS_ANIM_C_STATE_MARKER;
        cb = GLENN_YNTIS_ANIM_C_STATE_CALLBACK;
    }
    EntitySetState((Entity *)e, marker, cb);
    fn = GlennYntisState_Idle;
    do {} while (0);
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->queuedStateMarker = slot.s;
}

/* Glenn Yntis boss "idle anim" state: installs the attack event handler
 * on the event slot (+0x08) and CollectibleTickCallback on the tick slot
 * (+0x00), switches sprite to 0x2D688254 (boss idle frame), and clears
 * the +0x111 active-timer byte. Called by GlennYntisSelectRandomAnimState
 * when the idle animation is picked. */
void GlennYntisIdleAnimState(ShrineyGuardEntity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();

    do {} while (0);
    fn = (void (*)())GlennYntisAttackEventHandler;
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.eventMarker = slot.s;
    fn = CollectibleTickCallback;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = slot.s;
    SetEntitySpriteId((Entity *)e, SPR_GLENN_YNTIS_ANIM_A, 1);
    e->activeTimer = 0;
}

/* Sibling of GlennYntisIdleAnimState — same handler/tick install, just
 * uses sprite-id 0x2B79835D (alt boss frame B). */
void GlennYntisAnimStateB(ShrineyGuardEntity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();

    do {} while (0);
    fn = (void (*)())GlennYntisAttackEventHandler;
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.eventMarker = slot.s;
    fn = CollectibleTickCallback;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = slot.s;
    SetEntitySpriteId((Entity *)e, SPR_GLENN_YNTIS_ANIM_B, 1);
    e->activeTimer = 0;
}

/* Sibling of GlennYntisIdleAnimState — same handler/tick install, just
 * uses sprite-id 0x69588258 (alt boss frame C). */
void GlennYntisAnimStateC(ShrineyGuardEntity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();

    do {} while (0);
    fn = (void (*)())GlennYntisAttackEventHandler;
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.eventMarker = slot.s;
    fn = CollectibleTickCallback;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = slot.s;
    SetEntitySpriteId((Entity *)e, SPR_GLENN_YNTIS_ANIM_C, 1);
    e->activeTimer = 0;
}

INCLUDE_ASM("build/cxx", GlennYntisDefeatedState); /* src/cxx/boss_states.cc */

void GlennYntisVictoryCallback(u8 *e_raw) {
    Entity *entity = (Entity *)e_raw;
    PaddedSlotPair slot;
    s16 m1;
    void (*fn)();

    g_pGameState->direct_level_load = e_raw[0x110];
    ((SpriteRenderContextRef *)entity->spriteContext)->activeFlag = 0;
    SetAnimationActive(entity, 0);

    fn = CollectibleTickCallback;
    do {} while (0);
    m1 = -1;
    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = m1;
    slot.s[0].fn = fn;
    *(CallbackSlot *)&entity->tickMarker = slot.s[0];

    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = 0;
    slot.s[0].fn = NULL;
    *(CallbackSlot *)&entity->renderMarker = slot.s[0];

    e_raw[0x106] = 1;
}

/* =========================================================================
 *  SHRINEY GUARD (a.k.a. "Shriney Guard" / boss of MEGA level 5)
 * =========================================================================
 *
 *  Entity type  : ENTITY_TYPE_101_BOSS_SHRINEY_GUARD (0x65)
 *  Vtable       : SHRINEY_GUARD_VTABLE  @ D_800112A8
 *  Aux alloc    : 0x2710 (10000) bytes from BLB heap (auxiliary sprite stack)
 *  Init sprite  : 0xA8482860  (DOWN_MOUNTLET — boss base sprite, 0xA2 x 0xF0)
 *  Sprite roster:
 *      0xA8482860  BASE       — initial sprite (set in InitEntitySprite)
 *      0x09382152  IDLE       — passive idle pose
 *      0x4C106054  WINDUP     — attack windup (single-attack path)
 *      0x40106054  LOOP_LINK  — first frame of the looping-attack chain
 *      0x2C182010  LOOP_START — looping attack stun-window stance
 *      0x08192250  READY      — facing the player just before a slam
 *      0x085860D4  SLAM       — the actual slam animation (movement-driven)
 *      0x0A1820D4  DEATH      — death pose (set in ShrineyGuardDeathState)
 *  Anim helpers:
 *      SetAnimationLoopFrame(FE_START_LOOP) — slam-anim loop frame id
 *      SetAnimationLoopFrame(ANIM_SHRINEY_GUARD_LOOP_KEYFRAME) — looping-attack second-loop id
 *      SetAnimationSpriteCallback(FE_GOTO_START_LOOP) — anim-finished callback hash
 *
 *  Health: PlayerState.boss_hp (PLAYER_STATE_DATA[+0x1D]) is set to 3 by
 *  InitShrineyGuardBoss. ShrineyGuardBossEventHandler decrements it on damage event 0x1002
 *  and dispatches into ShrineyGuardStartLoopingAttackState while hp>0, or
 *  ShrineyGuardDeathState when hp reaches 0. Confirmed by runtime trace
 *  game_watcher/logs/struct_watch_20260621_110109.jsonl (boss_hp 3→2→1→0,
 *  three damage hits, then respawn on player death):
 *      f0405: spawn (boss_hp 0->3)
 *      f0592: hit 1 (shake=19, hp 3->2)
 *      f0805: hit 2 (shake=19, hp 2->1)
 *      f0929: player death  (shake=28)
 *      f1053: respawn (boss_hp 0->3)
 *      f1180,f1360,f1541: three damage hits → death (shake=19 throughout)
 *
 *  FSM markers (gp_rel pair: marker | callback):
 *      D_800A5BE8/EC  init-state         → BossRandomAttackChoice
 *      D_800A5BF0/F4  idle-timeout fires → ShrineyGuardAttackCounterState
 *      D_800A5BF8/FC  damage to death    → ShrineyGuardDeathState
 *      D_800A5C00/04  damage but alive   → ShrineyGuardStartLoopingAttackState
 *      D_800A5C08/0C  slam decel == 0    → ShrineyGuardReadyAttackState
 *      D_800A5C10/14  repeat (<3 attacks)→ ShrineyGuardAttackAnimState
 *      D_800A5C18/1C  finish (3 attacks) → ShrineyGuardIdleState
 *  (markers are tag 0xFFFF0000 so EntitySetState matches against them.)
 *
 *  Per-entity scratch layout (overlay on SpriteEntity, see ShrineyGuardEntity
 *  typedef above):
 *      +0x10C  readyFlag   — 0=idle, 1=slam-armed (set by AttackEventHandler),
 *                            2=stun/death (set by StartLoop & DeathState)
 *      +0x110  destLevel   — level number written to GS.direct_level_load on
 *                            victory (read from EntitySpawnData[+0xC] in init)
 *      +0x111  activeTimer — ShrineyGuardActiveEventHandler decrement target
 *      +0x112  idleTimeout — frames until boss issues next attack (init 0xB4
 *                            = 180 frames; BossRandomAttackChoice resets 0x5A)
 *      +0x113  stunTimer   — StartLoopAttackState arms with 5; StunTick decays
 *      +0x114  attackCounter — number of consecutive slams (resets at 3)
 *      +0x115  stunActive  — 1 while ReadyAttack windup is playing
 *      +0x118  slamVelocity  (s32, 16.16 fixed)  — see MoveCallback below
 *      +0x11C  slamFrameCounter (u8)             — see MoveCallback below
 *
 *  Slam physics (ShrineyGuardMoveCallback):
 *      max velocity = 0x50000   (~5.0 world-units per frame)
 *      accel        = +0x8000   (~0.5/frame) for the first 25 (0x19) frames
 *      decel        = -0x1800   (~0.094/frame) after frame 25
 *      direction    = sign from entity facing byte (+0x74: 0=right, 1=left)
 *      total slam   ≈ 78 frames (~1.56 s at 50fps) before vel reaches 0
 *      on vel == 0  → EntitySetState(D_800A5C08, ShrineyGuardReadyAttackState)
 *
 *  Magic event ARG constants (consumed by ShrineyGuardBossEventHandler, event==0x0001):
 *      FE_START_PROJECTILE (0x400B43A0)  spawn directional projectile  (offset ±0x38 X from facing)
 *      FE_SCREEN_SHAKE (0x18443181)  set GS+0x11A = 0x14           (intro/cinematic trigger)
 *      FE_START_FADE (0x46384180)  clear GS.level_active +
 *                  CreateFadeOverlayEntity()     (level-end fade)
 *  Magic event ARG (consumed by ShrineyGuardAttackEventHandler, event==1):
 *      FE_START_LOOP  player landed on head: install ShrineyGuardMoveCallback on
 *                  +0x1C/0x20 movement slot, set readyFlag=1, stunActive=0
 *
 *  Companion entities:
 *    - The shriney-styled sound-emitting CLAYBALL (entity type 0x5D) shares
 *      a name prefix but is implemented in clayball.c
 *      (InitBonusClayballEntity / ShrineyGuardSoundUpdateTick /
 *       ShrineyGuardEventWithSound / ShrineyGuardDestroyWithSoundCleanup).
 *      It is the audio-driven rolling variant the boss summons; it manages
 *      its own SPU voices and is NOT the boss entity itself.
 *
 *  Cross-references:
 *      docs/systems/boss-ai/boss-shriney-guard.md  (per-boss design notes)
 *      docs/systems/boss-entity-pattern.md         (shared boss layout)
 *      docs/systems/player/trace-findings.md       (runtime trace evidence)
 * ========================================================================= */

/* Boss-entity constructor invoked from EntityType101_Boss_ShrineyGuard_Init
 * in entinit.c. Allocates the 0x2710-byte auxiliary sprite stack from the
 * BLB heap, copies the player-state boss_hp byte (now 3) into aux[+0x100],
 * pointer-chases EntitySpawnData[+0xC] into main[+0x110] to remember the
 * destination level, installs SHRINEY_GUARD_VTABLE at +0x18, writes
 * PLAYER_STATE_DATA[+0x1D] = 3 (boss HP), then EntitySetState into the
 * D_800A5BE8 marker which dispatches BossRandomAttackChoice. Finally sets
 * the idle timeout (+0x112) to 0xB4 (180 frames) and arms +0x115. */
INCLUDE_ASM("build/cxx", InitShrineyGuardBoss); /* src/cxx/boss_make.cc */

/* Shared enemy per-tick driver used by the Shriney Guard, Glenn Yntis and
 * other "hit-on-bounce" enemies. Runs the entity's own update callback,
 * then — unless readyFlag (+0x10C) == 2 (stunned/death lockout) — invokes
 * the standard collision wrapper (CollisionCheckWrapper(2, 0x1000)) which
 * dispatches events 0x1001/0x1002 to whoever hits the boss. Finally
 * inspects the +0x106 death flag and runs the queued callback slot at
 * +0x98/0x9C if the entity has been marked dead. */
INCLUDE_ASM("build/cxx", EnemyUpdateWithCollisionAndDeath); /* src/cxx/foe_deaths.cc */

/* Per-tick callback installed by ShrineyGuardIdleState. Decrements the
 * idle-timeout byte and, when it hits 0, transitions through
 * D_800A5BF0 → ShrineyGuardAttackCounterState (i.e. boss has been idle
 * long enough; pick the next attack). Always also runs the shared
 * EnemyUpdateWithCollisionAndDeath tick so collision still fires. */
void ShrineyGuardIdleTickCallback(Entity *e) {
    ShrineyGuardEntity *entity = (ShrineyGuardEntity *)e;
    if (entity->idleTimeout != 0) {
        entity->idleTimeout -= 1;
        if (entity->idleTimeout == 0) {
            EntitySetState(e, SHRINEY_GUARD_IDLE_TIMEOUT_STATE_MARKER,
                           SHRINEY_GUARD_IDLE_TIMEOUT_STATE_CALLBACK);
        }
    }
    EnemyUpdateWithCollisionAndDeath(e);
}

/* Per-tick callback installed by ShrineyGuardStartLoopingAttackState. Counts
 * the 5-frame stun window down; once it elapses the boss is re-armed by
 * clearing stunActive (+0x115) and re-asserting readyFlag (+0x10C) = 1, so
 * the next player-bounce hit will trigger AttackEventHandler again. */
void ShrineyGuardStunTickCallback(Entity *e) {
    ShrineyGuardEntity *entity = (ShrineyGuardEntity *)e;
    if (entity->stunTimer != 0) {
        entity->stunTimer -= 1;
        if (entity->stunTimer == 0) {
            entity->stunActive = 0;
            entity->readyFlag = 1;
        }
    }
    EnemyUpdateWithCollisionAndDeath(e);
}

/* Master event dispatcher for boss-class entities (shared by Shriney
 * Guard, Glenn Yntis, Joe-Head-Joe, Klogg). Handles:
 *   event 0x0001 (script triggers) — fires several arg2-keyed magic
 *     constants:
 *       FE_START_PROJECTILE (0x400B43A0) → spawn a directional projectile via
 *                    InitDirectionalPositionEntity (X offset ±0x38 based
 *                    on facing +0x74).
 *       FE_SCREEN_SHAKE (0x18443181) → write GS+0x11A = 0x14 (intro/cinematic flag).
 *       FE_START_FADE (0x46384180) → clear GS.level_active + spawn a fade-overlay entity
 *                    (CreateFadeOverlayEntity), triggering the end-of-
 *                    level transition.
 *   event 0x1001 (player bounce land)  — sets readyFlag (+0x10C)=1 unless
 *     stunActive (+0x115) already set; dispatches the queued state slot.
 *   event 0x1002 (player attack hit)   — decrements PLAYER_STATE_DATA
 *     [+0x1D] (boss_hp). If hp>0 → EntitySetState(D_800A5C00,
 *     ShrineyGuardStartLoopingAttackState). If hp==0 → EntitySetState
 *     (D_800A5BF8, ShrineyGuardDeathState).
 *   event 0x1008 (force-death/cleanup) — synchronous teardown path. */
INCLUDE_ASM("build/cxx", ShrineyGuardBossEventHandler); /* src/cxx/guard_events.cc */

/* Wrapper-event-handler installed by ShrineyGuardReadyAttackState /
 * StartLoopAttackState / DeathState. Forwards events to ShrineyGuardBossEventHandler
 * (so damage/spawn/level-end still works) but also services event 0x0002
 * which is the per-tick "anim heartbeat" — used to count down activeTimer
 * (+0x111) and call SetAnimationTargetFrameIndex(-1) to drop the current animation
 * once it reaches zero (effectively a finite-time sprite). When the timer
 * is already 0, advances the queued-state slot. */
s32 ShrineyGuardActiveEventHandler(ShrineyGuardEntity *e, u32 event, u32 arg2, u32 arg3) {
    s32 result;
    u32 maskedEvent = event & 0xFFFF;
    result = ShrineyGuardBossEventHandler((Entity *)e, maskedEvent, arg2, arg3);
    if (maskedEvent == 2) {
        if (e->activeTimer != 0) {
            e->activeTimer -= 1;
            if (e->activeTimer == 0) {
                SetAnimationTargetFrameIndex((Entity *)e, -1);
            }
        } else {
            EntityProcessCallbackQueue((Entity *)e);
        }
    }
    return result;
}

/* Event handler installed by ShrineyGuardAttackAnimState (the slam-anim).
 * On event 0x0001 with arg2 == FE_START_LOOP (an anim-keyframe trigger fired
 * from inside the slam animation), it overwrites the entity's movement
 * slot (+0x1C/0x20) with ShrineyGuardMoveCallback, sets readyFlag
 * (+0x10C) = 1 and clears stunActive (+0x115). This is what kicks off
 * the horizontal slam: until this frame the boss was rooted; from this
 * frame on MoveCallback drives the velocity ramp. */
s32 ShrineyGuardAttackEventHandler(Entity *e, u32 event, u32 arg2, u32 arg3) {
    ShrineyGuardEntity *se = (ShrineyGuardEntity *)e;
    PadSlot slot;
    s16 m1;
    void (*fn)();
    s32 ret;
    u32 evt;

    evt = event & 0xFFFF;
    ret = ShrineyGuardBossEventHandler(e, evt, arg2, arg3);
    if (evt == 1 && arg2 == FE_START_LOOP) {
        fn = ShrineyGuardMoveCallback;
        do {} while (0);
        m1 = -1;
        slot.s.markerLo = 0;
        slot.s.markerHi = m1;
        slot.s.fn = fn;
        *(CallbackSlot *)&se->sprite.base.renderMarker = slot.s;
        se->readyFlag = 1;
        se->stunActive = 0;
    }
    return ret;
}

/* Movement callback installed mid-animation by AttackEventHandler. Each
 * tick:
 *   - increment +0x11C (slamFrameCounter, u8) — gated against 0xFF
 *   - if slamFrameCounter < 0x19 (25): add 0x8000 to +0x118
 *     (slamVelocity, s32 16.16), clamp at 0x50000 (~5.0/frame)
 *   - else: subtract 0x1800 from slamVelocity; if it reaches 0 dispatch
 *     EntitySetState(D_800A5C08, ShrineyGuardReadyAttackState).
 *   - apply ±slamVelocity to (worldX hi:lo at +0x68:+0x6C) according to
 *     facing byte (+0x74) — 0 = move right, 1 = move left.
 * Net effect: a 25-frame acceleration ramp followed by a 53-frame decel,
 * ~78 frames total (≈1.56 s at 50 fps PAL). */
INCLUDE_ASM("build/cxx", ShrineyGuardMoveCallback); /* src/cxx/boss_states.cc */

/* State entered from D_800A5BE8 (init) and from the idle-timeout marker.
 * Resets idleTimeout to 0x5A (90 frames ≈ 1.8 s — the time the boss
 * "shows" its next attack), then 50/50 RNG picks between the single
 * attack-windup path (ShrineyGuardSetAttackState) and the looping
 * attack path (ShrineyGuardSetLoopingAttackState). */
void BossRandomAttackChoice(Entity *e) {
    ShrineyGuardEntity *entity = (ShrineyGuardEntity *)e;
    entity->idleTimeout = 0x5A;
    if ((rand() & 1) == 0) {
        ShrineyGuardSetAttackState(e);
    } else {
        ShrineyGuardSetLoopingAttackState(e);
    }
}

/* Reached when the idle-timeout marker fires (boss has been idle long
 * enough). Counts how many slams have already been queued in this idle
 * cycle (+0x114, attackCounter): if < 3 → loop back through
 * SHRINEY_GUARD_REPEAT_ATTACK_STATE (ShrineyGuardAttackAnimState);
 * otherwise reset counter and dispatch SHRINEY_GUARD_FINISH_ATTACK_STATE
 * (ShrineyGuardIdleState) so the boss returns to the idle pose. */
void ShrineyGuardAttackCounterState(Entity *e) {
    ShrineyGuardEntity *entity = (ShrineyGuardEntity *)e;
    u8 *counter = &entity->attackCounter;
    (*counter)++;
    if (*counter < 3) {
        EntitySetState(e, SHRINEY_GUARD_REPEAT_ATTACK_STATE_MARKER,
                       SHRINEY_GUARD_REPEAT_ATTACK_STATE_CALLBACK);
    } else {
        EntitySetState(e, SHRINEY_GUARD_FINISH_ATTACK_STATE_MARKER,
                       SHRINEY_GUARD_FINISH_ATTACK_STATE_CALLBACK);
        *counter = 0;
    }
}

/* Switches the boss into its single attack-windup state: installs
 * ShrineyGuardBossEventHandler on the +0x08 event slot and ShrineyGuardIdleTickCallback
 * on the +0x00 tick slot, then switches the sprite to 0x4C106054
 * (WINDUP — animation frame the player can bounce on to trigger the
 * slam via AttackEventHandler/FE_START_LOOP). */
void ShrineyGuardSetAttackState(Entity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();

    do {} while (0);
    fn = (void (*)())ShrineyGuardBossEventHandler;
    do {} while (0);
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->eventMarker = slot.s;
    fn = ShrineyGuardIdleTickCallback;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->tickMarker = slot.s;
    SetEntitySpriteId(e, SPR_SHRINEY_GUARD_WINDUP, 1);
}

/* Variant of ShrineyGuardSetAttackState used for the chained/looping
 * attack: same handler+tick install but the sprite-id is 0x40106054 (the
 * LOOP_LINK frame), and additionally calls SetAnimationLoopFrame
 * (ANIM_SHRINEY_GUARD_LOOP_KEYFRAME) with ((u8*)e)[0x111]=2 packed in the delay slot, plus
 * SetAnimationSpriteCallback(FE_GOTO_START_LOOP) + SetAnimationFrameIndex(0)
 * to drive the looping-attack second-loop, and queues
 * ShrineyGuardSetAttackState on the +0x98 queued-state slot so each loop
 * iteration falls through to a single-attack windup. */
void ShrineyGuardSetLoopingAttackState(Entity *e) {
    TripadSlot slot;
    s16 m1;
    void (*fn)();

    do {} while (0);
    fn = (void (*)())ShrineyGuardActiveEventHandler;
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->eventMarker = slot.s;
    fn = ShrineyGuardIdleTickCallback;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->tickMarker = slot.s;
    SetEntitySpriteId(e, SPR_SHRINEY_GUARD_LOOP_LINK, 1);
    ((u8 *)e)[0x111] = 2;
    SetAnimationLoopFrame(e, ANIM_SHRINEY_GUARD_LOOP_KEYFRAME);
    SetAnimationSpriteCallback(e, FE_GOTO_START_LOOP);
    SetAnimationFrameIndex(e, 0);
    fn = ShrineyGuardSetAttackState;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    { SpriteEntity *se = (SpriteEntity *)e; *(CallbackSlot *)&se->queuedStateMarker = slot.s; }
}

/* Passive idle state, dispatched from the FINISH_ATTACK marker (after the
 * boss has slammed 3 times). Installs ShrineyGuardActiveEventHandler on
 * +0x08, clears activeTimer (+0x111) = 0, installs
 * EnemyUpdateWithCollisionAndDeath on +0x00, sets sprite-id 0x09382152
 * (IDLE pose), and queues BossRandomAttackChoice on the +0x98 queued-state
 * slot so the next idle-timeout will pick a fresh attack pattern. */
void ShrineyGuardIdleState(Entity *e) {
    SpriteEntity *se = (SpriteEntity *)e;
    PadSlot slot;
    s16 m1;
    void (*fn)();

    do {} while (0);
    fn = (void (*)())ShrineyGuardActiveEventHandler;
    do {} while (0);
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->eventMarker = slot.s;
    ((u8 *)e)[0x111] = 0;
    do {} while (0);
    fn = EnemyUpdateWithCollisionAndDeath;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->tickMarker = slot.s;
    SetEntitySpriteId(e, SPR_SHRINEY_GUARD_IDLE, 1);
    fn = BossRandomAttackChoice;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&se->queuedStateMarker = slot.s;
}

/* Slam-animation state, dispatched via the REPEAT_ATTACK marker (and
 * also re-entered each loop iteration). Installs ShrineyGuardAttack
 * EventHandler on +0x08 and EnemyUpdateWithCollisionAndDeath on +0x00,
 * sprite-id 0x085860D4 (SLAM frame), clears slamVelocity (+0x118) and
 * slamFrameCounter (+0x11C) so the upcoming AttackEventHandler/FE_START_LOOP
 * trigger can start the ramp from zero. Sets the anim loop frame to
 * FE_START_LOOP (so the keyframe fires) and the sprite callback to
 * FE_GOTO_START_LOOP (the shared anim-finished hash). */
void ShrineyGuardAttackAnimState(Entity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();

    do {} while (0);
    fn = (void (*)())ShrineyGuardAttackEventHandler;
    do {} while (0);
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->eventMarker = slot.s;
    fn = EnemyUpdateWithCollisionAndDeath;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->tickMarker = slot.s;
    SetEntitySpriteId(e, SPR_SHRINEY_GUARD_SLAM, 1);
    *(u32 *)((u8 *)e + 0x118) = 0;
    ((u8 *)e)[0x11C] = 0;
    SetAnimationLoopFrame(e, FE_START_LOOP);
    SetAnimationSpriteCallback(e, FE_GOTO_START_LOOP);
    SetAnimationFrameIndex(e, 0);
}
/* Entered from the D_800A5C08 marker (set by MoveCallback when the slam
 * velocity decays to 0). Sets stunActive (+0x115) = 1, calls
 * SetEntityFacingDirection(e, 2) (face the player), clears readyFlag
 * (+0x10C) = 0, installs ShrineyGuardActiveEventHandler on +0x08, clears
 * activeTimer (+0x111) = 0, installs EnemyUpdateWithCollisionAndDeath on
 * +0x00, sprite-id 0x08192250 (READY pose), and queues
 * BossRandomAttackChoice on +0x98 so the windup completion advances the
 * FSM. This is the "stand up and re-aim" moment between slams. */
/* ShrineyGuardReadyAttackState — sets stunActive (+0x115) = 1, readyFlag
 * (+0x10C) = 0, calls SetEntityFacingDirection(e, 2), installs
 * ShrineyGuardActiveEventHandler on +0x08, clears activeTimer (+0x111),
 * installs EnemyUpdateWithCollisionAndDeath on +0x00, sprite 0x08192250,
 * clears render slot, queues BossRandomAttackChoice on +0x98. */
void ShrineyGuardReadyAttackState(Entity *e) {
    PaddedSlotPair slot;
    s16 m1;
    void (*fn)();

    ((u8 *)e)[0x115] = 1;
    ((u8 *)e)[0x10C] = 0;
    SetEntityFacingDirection(e, 2);
    fn = (void (*)())ShrineyGuardActiveEventHandler;
    m1 = -1;
    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = m1;
    slot.s[0].fn = fn;
    *(CallbackSlot *)&e->eventMarker = slot.s[0];
    ((u8 *)e)[0x111] = 0;
    do {} while (0);
    fn = EnemyUpdateWithCollisionAndDeath;
    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = m1;
    slot.s[0].fn = fn;
    *(CallbackSlot *)&e->tickMarker = slot.s[0];
    SetEntitySpriteId(e, SPR_SHRINEY_GUARD_READY, 1);
    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = 0;
    slot.s[0].fn = NULL;
    *(CallbackSlot *)&e->renderMarker = slot.s[0];
    fn = BossRandomAttackChoice;
    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = m1;
    slot.s[0].fn = fn;
    { SpriteEntity *se = (SpriteEntity *)e; *(CallbackSlot *)&se->queuedStateMarker = slot.s[0]; }
}

/* Entered from ShrineyGuardBossEventHandler/event 0x1002 (damage but hp > 0). Sets
 * stunTimer (+0x113) = 5, clears stunActive (+0x115), sets readyFlag
 * (+0x10C) = 2 (stun lockout — prevents EnemyUpdateWithCollisionAndDeath
 * from re-firing collision until the stun expires), installs
 * ShrineyGuardActiveEventHandler on +0x08, clears activeTimer (+0x111) = 0,
 * installs ShrineyGuardStunTickCallback on +0x00, sprite-id 0x2C182010
 * (LOOP_START / stun pose), and queues ShrineyGuardAttackCounterState
 * on +0x98 so after the 5-frame stun the boss decides whether to repeat
 * or finish its attack chain.
 *
 * SKIP: cc1 register allocator picks v1 for fn-ptr load (v0 busy with byte
 * write constants 5/2), produces same 57 instrs but different reg choice. */
INCLUDE_ASM("build/cxx", ShrineyGuardStartLoopingAttackState); /* src/cxx/boss_states.cc */

/* Entered from ShrineyGuardBossEventHandler/event 0x1002 when boss_hp reaches 0.
 * Sprite-id 0x0A1820D4 (DEATH pose), writes g_pGameState[+0x19C] = 1 and
 * g_pGameState[+0x19D] = entity[+0x110] (the destination-level number
 * cached at init), sets readyFlag (+0x10C) = 2 (death lockout), installs
 * ShrineyGuardActiveEventHandler + EnemyUpdateWithCollisionAndDeath,
 * EntitySetRenderFlags(e, 0) to drop visibility, and queues
 * ShrineyGuardDeathCallback on +0x98 so the next queued-state dispatch
 * actually triggers the level transition. */
INCLUDE_ASM("build/cxx", ShrineyGuardDeathState); /* src/cxx/boss_states.cc */

/* Final death tick: copies the cached destination-level byte (+0x110,
 * set at init from EntitySpawnData[+0xC]) into GS.direct_level_load
 * (== 99 in vanilla MEGA → main menu / credits) and sets the entity-dead
 * flag (+0x106) = 1 so the entity-manager garbage-collects the boss next
 * tick. The DispatcherTickCallback running game-state then sees
 * direct_level_load != 0 and performs the cross-level transition. */
void ShrineyGuardDeathCallback(u8 *e) {
    g_pGameState->direct_level_load = e[0x110];
    e[0x106] = 1;
}

INCLUDE_ASM("build/cxx", InitJoeHeadJoeBoss); /* src/cxx/boss_make.cc */

void JoeHeadJoeBossDestructor(JoeHeadJoeEntity *entity, s32 flags) {
    entity->sprite.base.collisionVtable = &JOE_HEAD_JOE_BOSS_VTABLE;
    entity->voiceHandle = -1;
    entity->sprite.base.collisionVtable = &BOSS_SPU_CLEANUP_VTABLE;
    DestroyEntityAndFreeMemory(&entity->sprite, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

INCLUDE_ASM("build/cxx", JoeHeadJoeUpdateWithCollisionCheck); /* src/cxx/breakables.cc */

void JoeHeadJoe_CheckAttackAndUpdate(Entity *e) {
    JoeHeadJoeEntity *entity = (JoeHeadJoeEntity *)e;
    JoeHeadJoeCheckPlayerInAttackRange(e);
    if (entity->attackTimer != 0) {
        entity->attackTimer -= 1;
        if (entity->attackTimer == 0) {
            EntitySetState(e, JOE_HEAD_JOE_ATTACK_TIMEOUT_STATE_MARKER,
                           JOE_HEAD_JOE_ATTACK_TIMEOUT_STATE_CALLBACK);
        }
    }
    JoeHeadJoeUpdateWithCollisionCheck(e);
}

INCLUDE_ASM("build/cxx", JoeHeadJoeAttackEventHandler); /* src/cxx/boss_make.cc */

s32 JoeHeadJoeBounceEventHandler(Entity *e, u32 event, u32 arg2, u32 arg3) {
    s32 result;
    u32 maskedEvent = event & 0xFFFF;
    result = JoeHeadJoeAttackEventHandler(e, maskedEvent, arg2, arg3);
    if (maskedEvent == 2) {
        EntityProcessCallbackQueue(e);
    }
    return result;
}

s32 JoeHeadJoeDeathEventHandler(Entity *e, u32 event, u32 arg2, u32 arg3) {
    u32 maskedEvent = event & 0xFFFF;
    if (maskedEvent == 1) goto event_one;
    if (maskedEvent == 2) {
        EntityProcessCallbackQueue(e);
    }
    goto out;
event_one:
    if (arg2 == FE_START_FADE) {
        Entity *entity;
        g_pGameState->level_active = 0;
        entity = CreateFadeOverlayEntity((Entity *)AllocateFromHeap(g_pBlbHeapBase, 0x24, 1, 0));
        AddToZOrderList(g_pGameState, entity);
    }
out:
    return 0;
}

INCLUDE_ASM("build/cxx", JoeHeadJoeSelectAttackPattern); /* src/cxx/boss_states.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeCheckPlayerInAttackRange); /* src/cxx/boss_make.cc */

INCLUDE_ASM("build/cxx", JoeHeadJoeSetIdleState); /* src/cxx/boss_states.cc */

void JoeHeadJoeClearVoice(JoeHeadJoeEntity *e) {
    e->voiceHandle = -1;
}

/* JoeHeadJoeState_Turn — faces the player (direction = 2), clears
 * the misc counter at +0x117, re-arms the standard tick + bounce-event
 * handlers, sets the attack sprite (0x8A3809F2), and queues
 * JoeHeadJoeSetIdleState on the queued-state slot so the boss returns to
 * idle once the attack callback finishes. The byte-clear at +0x117 lives
 * in the SetEntityFacingDirection delay slot. */
void JoeHeadJoeState_Turn(JoeHeadJoeEntity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();

    ((u8 *)e)[0x117] = 0;
    SetEntityFacingDirection((Entity *)e, 2);
    fn = JoeHeadJoeUpdateWithCollisionCheck;
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = slot.s;
    fn = (void (*)())JoeHeadJoeBounceEventHandler;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.eventMarker = slot.s;
    SetEntitySpriteId((Entity *)e, SPR_BOSS_JOEHEAD_TURN, 1);
    fn = JoeHeadJoeSetIdleState;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.queuedStateMarker = slot.s;
}

/* JoeHeadJoeState_Hit — install active-mode callbacks on a Joe-Head-
 * Joe boss. Resets the per-state misc counter at +0x117 and arms the
 * "active" flag at +0x116, installs the standard
 * JoeHeadJoeUpdateWithCollisionCheck tick + JoeHeadJoeBounceEventHandler
 * event handlers, sets the active sprite (0x1A3109B2), and queues the
 * JoeHeadJoeMoveAndCheckAttack callback on the queued-state slot. */
void JoeHeadJoeState_Hit(JoeHeadJoeEntity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();

    ((u8 *)e)[0x117] = 0;
    ((u8 *)e)[0x116] = 1;
    do {} while (0);
    fn = JoeHeadJoeUpdateWithCollisionCheck;
    do {} while (0);
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = slot.s;
    fn = (void (*)())JoeHeadJoeBounceEventHandler;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.eventMarker = slot.s;
    SetEntitySpriteId((Entity *)e, SPR_BOSS_JOEHEAD_HIT, 1);
    fn = JoeHeadJoeMoveAndCheckAttack;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.queuedStateMarker = slot.s;
}

INCLUDE_ASM("build/cxx", JoeHeadJoeMoveAndCheckAttack); /* src/cxx/boss_make.cc */

void JoeHeadJoeClearVoiceAlt(JoeHeadJoeEntity *e) {
    e->voiceHandle = -1;
}

void JoeHeadJoeState_Attack1(JoeHeadJoeEntity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();

    ((u8 *)e)[0x117] = 0;
    do {} while (0);
    fn = JoeHeadJoeUpdateWithCollisionCheck;
    do {} while (0);
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = slot.s;
    fn = (void (*)())JoeHeadJoeBounceEventHandler;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.eventMarker = slot.s;
    SetEntitySpriteId((Entity *)e, SPR_BOSS_JOEHEAD_ATTACK_1, 1);
    fn = JoeHeadJoeSetIdleState;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.queuedStateMarker = slot.s;
}

void JoeHeadJoeState_Attack2(JoeHeadJoeEntity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();

    ((u8 *)e)[0x117] = 0;
    do {} while (0);
    fn = JoeHeadJoeUpdateWithCollisionCheck;
    do {} while (0);
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = slot.s;
    fn = (void (*)())JoeHeadJoeBounceEventHandler;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.eventMarker = slot.s;
    SetEntitySpriteId((Entity *)e, SPR_BOSS_JOEHEAD_ATTACK_2, 1);
    fn = JoeHeadJoeSetIdleState;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.queuedStateMarker = slot.s;
}

INCLUDE_ASM("build/cxx", JoeHeadJoeDeathAnimState); /* src/cxx/boss_states.cc */

void KloggDeathCallback(u8 *e) {
    Entity *entity = (Entity *)e;
    SpriteRenderContextRef *p = entity->spriteContext;
    p->activeFlag = 0;
    g_pGameState->direct_level_load = e[0x110];
    e[0x106] = 1;
}

INCLUDE_ASM("build/cxx", InitKloggBoss); /* src/cxx/boss_make.cc */

void KloggDestroyCallback(KloggBossEntity *e, u32 flags) {
    e->sprite.base.collisionVtable = &KLOGG_BOSS_VTABLE;
    StopSPUVoice(e->voiceHandle);
    e->voiceHandle = -1;
    DestroyEntityAndFreeMemory(&e->sprite, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)e, 0, 0);
    }
}

INCLUDE_ASM("build/cxx", SpawnParticleAndMenuEntity); /* src/cxx/boss_make.cc */

void KloggUpdateWithSound(Entity *e) {
    KloggBossEntity *entity = (KloggBossEntity *)e;
    UpdateEntitySoundPanning(e, entity->voiceHandle);
    if (entity->voicePanTimer != 0) {
        entity->voicePanTimer -= 1;
    }
    EntityUpdateCallback(e);
}

void KloggUpdateWithTimer(KloggBossEntity *e) {
    if (e->shortTimer != 0) {
        e->shortTimer -= 1;
        if (e->shortTimer == 0) {
            EntityProcessCallbackQueue((Entity *)e);
        }
    }
    UpdateEntitySoundPanning((Entity *)e, e->voiceHandle);
    if (e->voicePanTimer != 0) {
        e->voicePanTimer -= 1;
    }
    EntityUpdateCallback((Entity *)e);
}

INCLUDE_ASM("build/cxx", KloggEventHandler); /* src/cxx/klogg_events.cc */

s32 EntityCollision_EnemyHitWithCallback(Entity *e, u32 event, u32 arg2, u32 arg3) {
    s32 result;
    u32 maskedEvent = event & 0xFFFF;
    result = KloggEventHandler(e, maskedEvent, arg2, arg3);
    if (maskedEvent == 2) {
        EntityProcessCallbackQueue(e);
    }
    return result;
}

INCLUDE_ASM("build/cxx", KloggDeathEventHandler); /* src/cxx/boss_make.cc */

INCLUDE_ASM("build/cxx", KloggMoveToTargetPosition); /* src/cxx/boss_states.cc */

INCLUDE_ASM("build/cxx", KloggSpawnProjectilesCallback); /* src/cxx/klogg_throw.cc */

void KloggSetMoveState(Entity *e) {
    TripadSlot slot;
    s16 m1;
    void (*fn)();

    do {} while (0);
    fn = KloggMoveToTargetPosition;
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->renderMarker = slot.s;
    fn = KloggUpdateWithSound;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->tickMarker = slot.s;
    fn = (void (*)())KloggEventHandler;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->eventMarker = slot.s;
    SetEntitySpriteId(e, SPR_KLOGG_IDLE_1, 1);
    fn = KloggSpawnProjectilesCallback;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    { SpriteEntity *se = (SpriteEntity *)e; *(CallbackSlot *)&se->queuedStateMarker = slot.s; }
}

void KloggState_Idle(Entity *e) {
    PaddedSlotPair slot;
    s16 m1;
    void (*fn)();

    ((KloggBossEntity *)e)->shortTimer = 0xB4;
    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = 0;
    slot.s[0].fn = NULL;
    *(CallbackSlot *)&e->renderMarker = slot.s[0];
    fn = (void (*)())KloggUpdateWithTimer;
    m1 = -1;
    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = m1;
    slot.s[0].fn = fn;
    *(CallbackSlot *)&e->tickMarker = slot.s[0];
    fn = (void (*)())KloggEventHandler;
    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = m1;
    slot.s[0].fn = fn;
    *(CallbackSlot *)&e->eventMarker = slot.s[0];
    SetEntitySpriteId(e, SPR_KLOGG_IDLE_1, 1);
    fn = KloggSetMoveState;
    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = m1;
    slot.s[0].fn = fn;
    { SpriteEntity *se = (SpriteEntity *)e; *(CallbackSlot *)&se->queuedStateMarker = slot.s[0]; }
}

void KloggState_Hit(Entity *e) {
    PaddedSlotPair slot;
    s16 m1;
    void (*fn)();

    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = 0;
    slot.s[0].fn = NULL;
    *(CallbackSlot *)&e->renderMarker = slot.s[0];
    fn = KloggUpdateWithSound;
    m1 = -1;
    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = m1;
    slot.s[0].fn = fn;
    *(CallbackSlot *)&e->tickMarker = slot.s[0];
    fn = (void (*)())EntityCollision_EnemyHitWithCallback;
    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = m1;
    slot.s[0].fn = fn;
    *(CallbackSlot *)&e->eventMarker = slot.s[0];
    SetEntitySpriteId(e, SPR_KLOGG_HIT, 1);
    fn = KloggSetMoveState;
    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = m1;
    slot.s[0].fn = fn;
    { SpriteEntity *se = (SpriteEntity *)e; *(CallbackSlot *)&se->queuedStateMarker = slot.s[0]; }
}

INCLUDE_ASM("build/cxx", KloggDefeatState); /* src/cxx/boss_states.cc */

void MonkeyMageDeathCallback(u8 *e) {
    Entity *entity = (Entity *)e;
    SpriteRenderContextRef *p = entity->spriteContext;
    p->activeFlag = 0;
    g_pGameState->direct_level_load = e[0x106];
}

INCLUDE_ASM("build/cxx", MonkeyMageDestroyCallback); /* src/cxx/bosses.cc */

void MonkeyMagePartDestroyCallback(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &BOSS_SPU_CLEANUP_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void MonkeyMagePlatformDestroyCallback(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &BOSS_ENTITY_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void MonkeyMageForceFieldDestroyCallback(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &BOSS_AUX_ENTITY_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void MonkeyMageAuxDestroyCallback(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &MONKEY_MAGE_AUX_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void MonkeyMageBossPartDestroyCallback(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &BOSS_PARTICLE_SPAWN_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void MonkeyMageHUDDestroyCallback(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &BOSS_SPU_CLEANUP_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void func_8004F024(void) {
}

void func_8004F02C(void) {
}

void FreeEntityAllocOnly(Entity *e, u32 size);

void MonkeyMageSimpleDestroyCallback(Entity *entity, u32 flag) {
    entity->collisionVtable = &MONKEY_MAGE_SIMPLE_ALLOC_VTABLE;
    if (flag & 1) {
        FreeEntityAllocOnly(entity, 0x1C);
    }
}

void FreeEntityAllocOnly(Entity *e, u32 size) {
    FreeFromHeap(g_pBlbHeapBase, (u8 *)e, 0, 0);
}

extern void ApplyAnimationPositionOffsets();
extern void BadDogState_Idle();

extern void JoeHeadJoeState_HideAndNotifyGameState();

extern void JoeHeadJoeState_IdleAfterCollision();

extern void ClayballIndicatorWaitTick();
extern void ClayballIndicatorEventHandler();

/* bosses .sdata (0x800A5B60..0x800A5D10): {marker=0xFFFF0000, callback} descriptor
 * pairs for the Monkey Mage lightning / Monkey Mage / hazard / GlennYntis / ShrineyGuard / JoeHeadJoe / projectile
 * / clayball boss state machines, with three "END2" (0x32444E45) sentinel+pad
 * terminators embedded mid-table. Migrated from the pooled asm sdata blob
 * (sdata-under-split Phase 4). Address order == declaration order (cc1 2.7.2 emits
 * initialized .sdata in decl order). Eleven pairs carry friendly names
 * (forward-declared near the top of the file) used by matched code; the rest use
 * D_ names. Callbacks defined elsewhere are extern-declared; all cast to EntityCallback. */
extern void MonkeyMageLightningState_Hit();
extern void MonkeyMageState_Idle();
extern void MonkeyMageState_Die();
extern void MonkeyMageState_Hit();
extern void GlennYntisDefeatedState();
extern void ShrineyGuardDeathState();
extern void ShrineyGuardStartLoopingAttackState();
extern void JoeHeadJoeSelectAttackPattern();
extern void JoeHeadJoeDeathAnimState();
extern void KloggDefeatState();
u32 D_800A5B60 asm("D_800A5B60") = 0xFFFF0000;
EntityCallback D_800A5B64 asm("D_800A5B64") = (EntityCallback)MonkeyMageLightningState_Idle;
u32 MONKEY_MAGE_LIGHTNING_HIT_STATE_MARKER asm("D_800A5B68") = 0xFFFF0000;
EntityCallback MONKEY_MAGE_LIGHTNING_HIT_STATE_CALLBACK asm("D_800A5B6C") = (EntityCallback)MonkeyMageLightningState_Hit;
u32 D_800A5B70 asm("D_800A5B70") = 0xFFFF0000;
EntityCallback D_800A5B74 asm("D_800A5B74") = (EntityCallback)MonkeyMageState_Idle;
u32 D_800A5B78 asm("D_800A5B78") = 0xFFFF0000;
EntityCallback D_800A5B7C asm("D_800A5B7C") = (EntityCallback)MonkeyMageState_Die;
u32 D_800A5B80 asm("D_800A5B80") = 0xFFFF0000;
EntityCallback D_800A5B84 asm("D_800A5B84") = (EntityCallback)MonkeyMageState_Hit;
u32 D_800A5B88 asm("D_800A5B88") = 0xFFFF0000;
EntityCallback D_800A5B8C asm("D_800A5B8C") = (EntityCallback)EntityStopSound;
u32 D_800A5B90 asm("D_800A5B90") = 0xFFFF0000;
EntityCallback D_800A5B94 asm("D_800A5B94") = (EntityCallback)GlennYntisState_Idle;
u32 HAZARD_TIMER_EXPIRED_STATE_MARKER asm("D_800A5B98") = 0xFFFF0000;
EntityCallback HAZARD_TIMER_EXPIRED_STATE_CALLBACK asm("D_800A5B9C") = (EntityCallback)HazardSelectRandomBehavior;
u32 D_800A5BA0 asm("D_800A5BA0") = 0xFFFF0000;
EntityCallback D_800A5BA4 asm("D_800A5BA4") = (EntityCallback)GlennYntisState_Aggro;
u32 D_800A5BA8 asm("D_800A5BA8") = 0xFFFF0000;
EntityCallback D_800A5BAC asm("D_800A5BAC") = (EntityCallback)GlennYntisState_Hit1;
u32 D_800A5BB0 asm("D_800A5BB0") = 0xFFFF0000;
EntityCallback D_800A5BB4 asm("D_800A5BB4") = (EntityCallback)GlennYntisDefeatedState;
u32 D_800A5BB8 asm("D_800A5BB8") = 0xFFFF0000;
EntityCallback D_800A5BBC asm("D_800A5BBC") = (EntityCallback)GlennYntisState_Hit2;
u32 HAZARD_STOP_SOUND_STATE_MARKER asm("D_800A5BC0") = 0xFFFF0000;
EntityCallback HAZARD_STOP_SOUND_STATE_CALLBACK asm("D_800A5BC4") = (EntityCallback)HazardStopSound;
u32 HAZARD_IDLE_WITH_SOUND_STATE_MARKER asm("D_800A5BC8") = 0xFFFF0000;
EntityCallback HAZARD_IDLE_WITH_SOUND_STATE_CALLBACK asm("D_800A5BCC") = (EntityCallback)HazardStopSoundAlt;
u32 GLENN_YNTIS_ANIM_B_STATE_MARKER asm("D_800A5BD0") = 0xFFFF0000;
EntityCallback GLENN_YNTIS_ANIM_B_STATE_CALLBACK asm("D_800A5BD4") = (EntityCallback)GlennYntisAnimStateB;
u32 GLENN_YNTIS_ANIM_IDLE_STATE_MARKER asm("D_800A5BD8") = 0xFFFF0000;
EntityCallback GLENN_YNTIS_ANIM_IDLE_STATE_CALLBACK asm("D_800A5BDC") = (EntityCallback)GlennYntisIdleAnimState;
u32 GLENN_YNTIS_ANIM_C_STATE_MARKER asm("D_800A5BE0") = 0xFFFF0000;
EntityCallback GLENN_YNTIS_ANIM_C_STATE_CALLBACK asm("D_800A5BE4") = (EntityCallback)GlennYntisAnimStateC;
u32 D_800A5BE8 asm("D_800A5BE8") = 0xFFFF0000;
EntityCallback D_800A5BEC asm("D_800A5BEC") = (EntityCallback)BossRandomAttackChoice;
u32 SHRINEY_GUARD_IDLE_TIMEOUT_STATE_MARKER asm("D_800A5BF0") = 0xFFFF0000;
EntityCallback SHRINEY_GUARD_IDLE_TIMEOUT_STATE_CALLBACK asm("D_800A5BF4") = (EntityCallback)ShrineyGuardAttackCounterState;
u32 D_800A5BF8 asm("D_800A5BF8") = 0xFFFF0000;
EntityCallback D_800A5BFC asm("D_800A5BFC") = (EntityCallback)ShrineyGuardDeathState;
u32 D_800A5C00 asm("D_800A5C00") = 0xFFFF0000;
EntityCallback D_800A5C04 asm("D_800A5C04") = (EntityCallback)ShrineyGuardStartLoopingAttackState;
u32 D_800A5C08 asm("D_800A5C08") = 0xFFFF0000;
EntityCallback D_800A5C0C asm("D_800A5C0C") = (EntityCallback)ShrineyGuardReadyAttackState;
u32 SHRINEY_GUARD_REPEAT_ATTACK_STATE_MARKER asm("D_800A5C10") = 0xFFFF0000;
EntityCallback SHRINEY_GUARD_REPEAT_ATTACK_STATE_CALLBACK asm("D_800A5C14") = (EntityCallback)ShrineyGuardAttackAnimState;
u32 SHRINEY_GUARD_FINISH_ATTACK_STATE_MARKER asm("D_800A5C18") = 0xFFFF0000;
EntityCallback SHRINEY_GUARD_FINISH_ATTACK_STATE_CALLBACK asm("D_800A5C1C") = (EntityCallback)ShrineyGuardIdleState;
u32 JOE_HEAD_JOE_ATTACK_TIMEOUT_STATE_MARKER asm("D_800A5C20") = 0xFFFF0000;
EntityCallback JOE_HEAD_JOE_ATTACK_TIMEOUT_STATE_CALLBACK asm("D_800A5C24") = (EntityCallback)JoeHeadJoeSelectAttackPattern;
u32 D_800A5C28 asm("D_800A5C28") = 0xFFFF0000;
EntityCallback D_800A5C2C asm("D_800A5C2C") = (EntityCallback)JoeHeadJoeDeathAnimState;
u32 D_800A5C30 asm("D_800A5C30") = 0xFFFF0000;
EntityCallback D_800A5C34 asm("D_800A5C34") = (EntityCallback)JoeHeadJoeState_Hit;
u32 D_800A5C38 asm("D_800A5C38") = 0xFFFF0000;
EntityCallback D_800A5C3C asm("D_800A5C3C") = (EntityCallback)JoeHeadJoeState_Attack1;
u32 D_800A5C40 asm("D_800A5C40") = 0xFFFF0000;
EntityCallback D_800A5C44 asm("D_800A5C44") = (EntityCallback)JoeHeadJoeState_Attack2;
u32 D_800A5C48 asm("D_800A5C48") = 0xFFFF0000;
EntityCallback D_800A5C4C asm("D_800A5C4C") = (EntityCallback)JoeHeadJoeClearVoice;
u32 D_800A5C50 asm("D_800A5C50") = 0xFFFF0000;
EntityCallback D_800A5C54 asm("D_800A5C54") = (EntityCallback)JoeHeadJoeClearVoiceAlt;
u32 D_800A5C58 asm("D_800A5C58") = 0xFFFF0000;
EntityCallback D_800A5C5C asm("D_800A5C5C") = (EntityCallback)KloggState_Idle;
u32 D_800A5C60 asm("D_800A5C60") = 0xFFFF0000;
EntityCallback D_800A5C64 asm("D_800A5C64") = (EntityCallback)KloggDefeatState;
u32 D_800A5C68 asm("D_800A5C68") = 0xFFFF0000;
EntityCallback D_800A5C6C asm("D_800A5C6C") = (EntityCallback)KloggState_Hit;
