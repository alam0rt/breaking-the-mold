/*
 * The bosses' simpler states, ticks and event handlers, and their destructors.
 *
 * @symbol _._6Entity            DestroyEntityAndFreeMemory
 * @symbol __11FadeOverlay       CreateFadeOverlayEntity
 * @symbol _vt.9BossEnemy        D_80011388
 * @symbol _vt.10EntityBase      D_800113A8
 * @symbol _vt.10GlennYntis      D_800112C8
 * @symbol _._10GlennYntis       EntityDestructor_WithSPUVoiceStopAndClear
 * @symbol _vt.7JoeHead          D_80011288
 * @symbol _._7JoeHead           JoeHeadJoeBossDestructor
 * @symbol _vt.5Klogg            D_80011268
 * @symbol _._5Klogg             KloggDestroyCallback
 * @symbol _._9BossKind1         MonkeyMagePartDestroyCallback
 * @symbol _vt.7BossBar          D_800112E8
 * @symbol _._7BossBar           MonkeyMagePlatformDestroyCallback
 * @symbol _vt.5Staff            D_80011328
 * @symbol _._5Staff             MonkeyMageForceFieldDestroyCallback
 * @symbol _vt.7Sparkle          D_80011348
 * @symbol _._7Sparkle           MonkeyMageAuxDestroyCallback
 * @symbol _vt.7Emitter          D_80011368
 * @symbol _._7Emitter           MonkeyMageBossPartDestroyCallback
 * @symbol _._9BossKind2         MonkeyMageHUDDestroyCallback
 * @symbol _vt.5Plain            D_800113A8
 * @symbol _._5Plain             MonkeyMageSimpleDestroyCallback
 * @symbol __dl__5PlainPvUi      FreeEntityAllocOnly
 * @const MonkeyMageLightningState_Hit D_800A5B68
 * @const HazardSelectRandomBehavior D_800A5B98
 * @const HazardStopSound D_800A5BC0
 * @const HazardStopSoundAlt D_800A5BC8
 * @const GlennYntisAnimStateB D_800A5BD0
 * @const GlennYntisIdleAnimState D_800A5BD8
 * @const GlennYntisAnimStateC D_800A5BE0
 * @const ShrineyGuardAttackCounterState D_800A5BF0
 * @const ShrineyGuardAttackAnimState D_800A5C10
 * @const ShrineyGuardIdleState D_800A5C18
 * @const JoeHeadJoeSelectAttackPattern D_800A5C20
 */
#include "game.hh"

extern "C" {
void EntitySetRenderFlags(Entity *e, s32 flags);
void SetAnimationActive(Entity *e, s32 on);
void SetAnimationLoopFrame(Entity *e, u32 cue);
void SetAnimationSpriteCallback(Entity *e, u32 cue);
void SetAnimationFrameCallback(Entity *e, u32 cue);
void SetAnimationFrameIndex(Entity *e, s16 frame);
void CollectibleTickCallback(Entity *e);
void EnemyUpdateWithCollisionAndDeath(Entity *e);
void JoeHeadJoeCheckPlayerInAttackRange(Entity *e);
void JoeHeadJoeUpdateWithCollisionCheck(Entity *e);
}

/* Play the start once, then loop between two marked frames. */
#define LOOP_BETWEEN_MARKS(e, first) \
    SetAnimationLoopFrame(e, first); \
    SetAnimationSpriteCallback(e, 0x02421405); \
    SetAnimationFrameIndex(e, 0)

/* The bubble round the Monkey Mage. */
struct Sparkle : Entity { u8 off, fade; ~Sparkle(); }; /* 100 */

extern "C" {
s32 EntitySetReadyFlag(Sparkle *e, u16 ev) {
    if (ev == 2) e->off = 1;
    return 0;
}
s32 BackgroundSparkleContactEventHandler(Sparkle *e, u16 ev) {
    if (ev == 2 && e->off) {
        e->ctx->visible = 0;
        SetAnimationTargetFrameIndex(e, e->frame);
        EntitySetRenderFlags(e, 0);
    }
    return 0;
}
void InitBackgroundSparkleRevealState(Sparkle *e) {
    e->off = 1;
    SetAnimationTargetFrameIndex(e, -1);
    SetAnimationFrameCallback(e, 0x02421405);
}
void SetEntityAnimationState(Sparkle *e) {
    e->ctx->visible = 1;
    e->off = 0;
    EntitySetRenderFlags(e, 1);
    LOOP_BETWEEN_MARKS(e, 0x01084280);
}
void StartBackgroundSparkleFade(Sparkle *e) { e->fade = 20; }
}

/* The Monkey Mage's lightning staff. */
struct Staff : Entity {
    u8 p100, done; u8 p102[0xB], shielded;  /* 101, 10D */
    void Tick() asm("EntityTickWithReadyCheck");
    s32 OnCount(u16 ev, s32 arg, Entity *from) asm("MonkeyMageLightningEventHandlerWithCounter");
    s32 OnEnd(u16 ev, s32 arg, Entity *from) asm("MonkeyMageLightningEventHandlerWithComplete");
    void Hit() asm("MonkeyMageLightningState_Hit");
    void Attack() asm("MonkeyMageLightningState_Attack");
    void AttackWait() asm("MonkeyMageLightningState_AttackWait");
    ~Staff();
};
extern "C" {
void EntityTickWithReadyCheck(Staff *e) {
    EntityUpdateCallback(e);
    if (e->done) g_pGameState->Send(3, 0, e);
}
s32 MonkeyMageLightningEventHandler(Staff *e, u16 ev, s32 arg) {
    switch (ev) {
    case 0x1001:
        EntitySetState(e, (TickFn)&Staff::Hit);
        break;
    case 0x1016:
        e->done = 1;
        break;
    case 1:
        switch ((u32)arg) {
        case 0xB0C10420:
            e->shielded = 0;
            break;
        case 0x10D86282:
            e->shielded = 1;
            break;
        }
        break;
    }
    return 0;
}
s32 MonkeyMageLightningEventHandlerWithComplete(Staff *e, u16 ev, s32 arg) {
    MonkeyMageLightningEventHandler(e, ev, arg);
    if (ev == 2) EntityProcessCallbackQueue(e);
    return 0;
}
void MonkeyMageLightningState_Idle(Staff *e) {
    e->SetTick((TickFn)&Staff::Tick);
    e->SetEvent((EventFn)&Staff::OnCount);
    SetEntitySpriteId(e, 0x883D14B4, 1);
    e->SetQueued((TickFn)&Staff::Attack);
}
void MonkeyMageLightningState_Attack(Staff *e) {
    e->SetTick((TickFn)&Staff::Tick);
    e->SetEvent((EventFn)&Staff::OnEnd);
    SetEntitySpriteId(e, 0x10057441, 1);
    e->SetQueued((TickFn)&Staff::AttackWait);
}
}

struct Mage : Entity {
    u8 p100[4]; u16 timer; u8 gone, p107[9], loops, shielded, open, p113[0x21]; /* 104, 106, 110 .. 112 */
    Sparkle *shield;                        /* 134 */
    u8 p138, step, steps, p13B; Point *path; u8 level, p141[3]; s32 voice; /* 139 .. 144 */
    void Tick() asm("MonkeyMageTickCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("MonkeyMageEventHandler");
    void Idle() asm("MonkeyMageState_Idle");
};
extern "C" {
void EntityTickWithShortTimer(Mage *e) {
    if (e->timer && --e->timer == 0) EntityProcessCallbackQueue(e);
    EntityUpdateCallback(e);
}
s32 MonkeyMageEventHandlerWithComplete(Mage *e, u16 ev, s32 arg, Entity *from) {
    s32 result = e->OnEvent(ev, arg, from);
    if (ev == 2) EntityProcessCallbackQueue(e);
    return result;
}
s32 MonkeyMageIdleEventHandler(Mage *e, u16 ev, s32 arg, Entity *from) {
    s32 result = e->OnEvent(ev, arg, from);
    if (ev == 2) {
        e->shielded = 1;
        if (--e->loops == 0) EntityProcessCallbackQueue(e);
        else if (e->loops == 1) StartBackgroundSparkleFade(e->shield);
    }
    return result;
}
void EntityFollowPathTick(Mage *e) {
    if (e->step >= e->steps) {
        EntityProcessCallbackQueue(e);
        return;
    }
    e->x = e->path[e->step].x;
    e->y = e->path[e->step].y;
    e->step++;
}
void EntityStopSound(Mage *e) {
    StopSPUVoice(e->voice);
    e->voice = -1;
}
void MonkeyMageState_HitRecover(Mage *e) {
    SetEntityAnimationState(e->shield);
    e->Idle();
    e->shielded = 2;
    SetAnimationFrameIndex(e, 8);
}
void MonkeyMageState_DeathEnd(Mage *e) {
    g_pGameState->f148 = e->level;
    e->ctx->visible = 0;
    SetAnimationActive(e, 0);
    e->SetTick((TickFn)&Mage::Tick);
    e->SetRender(0);
    e->gone = 1;
}
}

/* The bosses that are also enemies. */
struct BossEnemy : Entity {
    u8 p100[6], gone, p107[5], ready, p10D[3]; /* 106, 10C */
    ~BossEnemy() { }
};

struct GlennYntis : BossEnemy {
    u8 level, loops, repeats, p113; u16 timer; s32 voice; /* 110 .. 112, 114, 118 */
    void PlainTick() asm("CollectibleTickCallback");
    void Tick() asm("Hazard_TickWithBehaviorTransition");
    s32 OnIdle(u16 ev, s32 arg, Entity *from) asm("GlennYntisEventHandler");
    s32 OnOpen(u16 ev, s32 arg, Entity *from) asm("GlennYntisDamageEventHandler");
    s32 OnAttack(u16 ev, s32 arg, Entity *from) asm("GlennYntisAttackEventHandler");
    void Idle() asm("GlennYntisState_Idle");
    void AfterIdle() asm("HazardSelectRandomBehavior");
    void Attacks() asm("GlennYntisSetPhaseFromHP");
    void PickAttack() asm("GlennYntisSelectRandomAnimState");
    void StopIdleSound() asm("HazardStopSound");
    void StopHitSound() asm("HazardStopSoundAlt");
    void AttackA() asm("GlennYntisIdleAnimState");
    void AttackB() asm("GlennYntisAnimStateB");
    void AttackC() asm("GlennYntisAnimStateC");
    ~GlennYntis();
};
GlennYntis::~GlennYntis() {
    StopSPUVoice(voice);
    voice = -1;
}
extern "C" {
void Hazard_TickWithBehaviorTransition(GlennYntis *e) {
    CollectibleTickCallback(e);
    if (e->timer && --e->timer == 0) EntitySetState(e, (TickFn)&GlennYntis::AfterIdle);
}
void GlennYntisState_Idle(GlennYntis *e) {
    e->voice = PlayEntityPositionSound(e, 0x7A318245);
    e->timer = 300;
    e->SetEvent((EventFn)&GlennYntis::OnIdle);
    e->SetTick((TickFn)&GlennYntis::Tick);
    SetEntitySpriteId(e, 0x8068815C, 1);
    EntitySetCallback(e, (TickFn)&GlennYntis::StopIdleSound);
}
void HazardStopSound(GlennYntis *e) {
    StopSPUVoice(e->voice);
    e->voice = -1;
}
void GlennYntisState_Aggro(GlennYntis *e) {
    e->SetEvent((EventFn)&GlennYntis::OnOpen);
    e->SetTick((TickFn)&GlennYntis::PlainTick);
    SetEntitySpriteId(e, 0xC8F90114, 1);
    LOOP_BETWEEN_MARKS(e, 0x01084280);
    e->loops = 3;
    e->SetQueued((TickFn)&GlennYntis::Attacks);
}
void GlennYntisState_Hit1(GlennYntis *e) {
    e->voice = PlayEntityPositionSound(e, 0x62318245);
    e->SetEvent((EventFn)&GlennYntis::OnAttack);
    e->SetTick((TickFn)&GlennYntis::PlainTick);
    SetEntitySpriteId(e, 0x407801D0, 1);
    e->loops = 0;
    e->repeats = 0;
    e->SetQueued((TickFn)&GlennYntis::Idle);
    EntitySetCallback(e, (TickFn)&GlennYntis::StopHitSound);
}
void HazardStopSoundAlt(GlennYntis *e) {
    StopSPUVoice(e->voice);
    e->voice = -1;
}
void GlennYntisState_Hit2(GlennYntis *e) {
    e->SetEvent((EventFn)&GlennYntis::OnAttack);
    e->SetTick((TickFn)&GlennYntis::PlainTick);
    SetEntitySpriteId(e, 0x407801DC, 1);
    e->loops = 0;
    e->repeats = 0;
    e->SetQueued((TickFn)&GlennYntis::Attacks);
}
void GlennYntisSetPhaseFromHP(GlennYntis *e) {
    e->repeats = 5 - g_pPlayerState->bossHP;
    e->PickAttack();
    e->SetQueued((TickFn)&GlennYntis::Idle);
}
void HazardSelectRandomBehavior(GlennYntis *e) {
    e->repeats = 0;
    e->PickAttack();
    e->SetQueued((TickFn)&GlennYntis::Idle);
}
void GlennYntisSelectRandomAnimState(GlennYntis *e) {
    u32 r = rand() & 7;
    if (r < 3) EntitySetState(e, (TickFn)&GlennYntis::AttackB);
    else if (r < 6) EntitySetState(e, (TickFn)&GlennYntis::AttackA);
    else EntitySetState(e, (TickFn)&GlennYntis::AttackC);
    e->SetQueued((TickFn)&GlennYntis::Idle);
}
void GlennYntisIdleAnimState(GlennYntis *e) {
    e->SetEvent((EventFn)&GlennYntis::OnAttack);
    e->SetTick((TickFn)&GlennYntis::PlainTick);
    SetEntitySpriteId(e, 0x2D688254, 1);
    e->loops = 0;
}
void GlennYntisAnimStateB(GlennYntis *e) {
    e->SetEvent((EventFn)&GlennYntis::OnAttack);
    e->SetTick((TickFn)&GlennYntis::PlainTick);
    SetEntitySpriteId(e, 0x2B79835D, 1);
    e->loops = 0;
}
void GlennYntisAnimStateC(GlennYntis *e) {
    e->SetEvent((EventFn)&GlennYntis::OnAttack);
    e->SetTick((TickFn)&GlennYntis::PlainTick);
    SetEntitySpriteId(e, 0x69588258, 1);
    e->loops = 0;
}
void GlennYntisVictoryCallback(GlennYntis *e) {
    g_pGameState->f148 = e->level;
    e->ctx->visible = 0;
    SetAnimationActive(e, 0);
    e->SetTick((TickFn)&GlennYntis::PlainTick);
    e->SetRender(0);
    e->gone = 1;
}
}

struct Guard : BossEnemy {
    u8 level, loops, repeats, stun, rolls, open, p116[2]; s32 speed; u8 p11C; /* 110 .. 115, 118 */
    void PlainTick() asm("EnemyUpdateWithCollisionAndDeath");
    void IdleTick() asm("ShrineyGuardIdleTickCallback");
    void Move() asm("ShrineyGuardMoveCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ShrineyGuardBossEventHandler");
    s32 OnLoop(u16 ev, s32 arg, Entity *from) asm("ShrineyGuardActiveEventHandler");
    s32 OnRoll(u16 ev, s32 arg, Entity *from) asm("ShrineyGuardAttackEventHandler");
    void Choose() asm("BossRandomAttackChoice");
    void NextRoll() asm("ShrineyGuardAttackCounterState");
    void WindUp() asm("ShrineyGuardSetAttackState");
    void WindUpTwice() asm("ShrineyGuardSetLoopingAttackState");
    void Spit() asm("ShrineyGuardIdleState");
    void Roll() asm("ShrineyGuardAttackAnimState");
};
extern "C" {
void ShrineyGuardIdleTickCallback(Guard *e) {
    if (e->repeats && --e->repeats == 0) EntitySetState(e, (TickFn)&Guard::NextRoll);
    EnemyUpdateWithCollisionAndDeath(e);
}
void ShrineyGuardStunTickCallback(Guard *e) {
    if (e->stun && --e->stun == 0) {
        e->open = 0;
        e->ready = 1;
    }
    EnemyUpdateWithCollisionAndDeath(e);
}
s32 ShrineyGuardActiveEventHandler(Guard *e, u16 ev, s32 arg, Entity *from) {
    s32 result = e->OnEvent(ev, arg, from);
    if (ev == 2) {
        if (e->loops) {
            if (--e->loops == 0) SetAnimationTargetFrameIndex(e, -1);
        } else EntityProcessCallbackQueue(e);
    }
    return result;
}
s32 ShrineyGuardAttackEventHandler(Guard *e, u16 ev, s32 arg, Entity *from) {
    s32 result = e->OnEvent(ev, arg, from);
    if (ev == 1 && arg == 0x01084280) {
        e->SetRender((TickFn)&Guard::Move);
        e->ready = 1;
        e->open = 0;
    }
    return result;
}
void BossRandomAttackChoice(Guard *e) {
    e->repeats = 90;
    if (!(rand() & 1)) e->WindUp();
    else e->WindUpTwice();
}
void ShrineyGuardAttackCounterState(Guard *e) {
    if (++e->rolls < 3) EntitySetState(e, (TickFn)&Guard::Roll);
    else {
        EntitySetState(e, (TickFn)&Guard::Spit);
        e->rolls = 0;
    }
}
void ShrineyGuardSetAttackState(Guard *e) {
    e->SetEvent((EventFn)&Guard::OnEvent);
    e->SetTick((TickFn)&Guard::IdleTick);
    SetEntitySpriteId(e, 0x4C106054, 1);
}
void ShrineyGuardSetLoopingAttackState(Guard *e) {
    e->SetEvent((EventFn)&Guard::OnLoop);
    e->SetTick((TickFn)&Guard::IdleTick);
    SetEntitySpriteId(e, 0x40106054, 1);
    e->loops = 2;
    LOOP_BETWEEN_MARKS(e, 0xC00200C9);
    e->SetQueued((TickFn)&Guard::WindUp);
}
void ShrineyGuardIdleState(Guard *e) {
    e->SetEvent((EventFn)&Guard::OnLoop);
    e->loops = 0;
    e->SetTick((TickFn)&Guard::PlainTick);
    SetEntitySpriteId(e, 0x09382152, 1);
    e->SetQueued((TickFn)&Guard::Choose);
}
void ShrineyGuardAttackAnimState(Guard *e) {
    e->SetEvent((EventFn)&Guard::OnRoll);
    e->SetTick((TickFn)&Guard::PlainTick);
    SetEntitySpriteId(e, 0x085860D4, 1);
    e->speed = 0;
    e->p11C = 0;
    LOOP_BETWEEN_MARKS(e, 0x01084280);
}
void ShrineyGuardReadyAttackState(Guard *e) {
    e->open = 1;
    e->ready = 0;
    SetEntityFacingDirection(e, 2);
    e->SetEvent((EventFn)&Guard::OnLoop);
    e->loops = 0;
    e->SetTick((TickFn)&Guard::PlainTick);
    SetEntitySpriteId(e, 0x08192250, 1);
    e->SetRender(0);
    e->SetQueued((TickFn)&Guard::Choose);
}
void ShrineyGuardDeathCallback(Guard *e) {
    g_pGameState->f148 = e->level;
    e->gone = 1;
}
}

struct JoeHead : BossEnemy {
    u8 level, p111; u16 timer; u8 p114[2], hurt, walking; s32 voice; /* 110, 112, 116 .. 118 */
    void Tick() asm("JoeHeadJoeUpdateWithCollisionCheck");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("JoeHeadJoeAttackEventHandler");
    s32 OnEnd(u16 ev, s32 arg, Entity *from) asm("JoeHeadJoeBounceEventHandler");
    void Idle() asm("JoeHeadJoeSetIdleState");
    void Walk() asm("JoeHeadJoeMoveAndCheckAttack");
    void PickAttack() asm("JoeHeadJoeSelectAttackPattern");
    ~JoeHead();
};
JoeHead::~JoeHead() { voice = -1; }
extern "C" {
void JoeHeadJoe_CheckAttackAndUpdate(JoeHead *e) {
    JoeHeadJoeCheckPlayerInAttackRange(e);
    if (e->timer && --e->timer == 0) EntitySetState(e, (TickFn)&JoeHead::PickAttack);
    JoeHeadJoeUpdateWithCollisionCheck(e);
}
s32 JoeHeadJoeBounceEventHandler(JoeHead *e, u16 ev, s32 arg, Entity *from) {
    s32 result = e->OnEvent(ev, arg, from);
    if (ev == 2) EntityProcessCallbackQueue(e);
    return result;
}
s32 JoeHeadJoeDeathEventHandler(JoeHead *e, u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case 2:
        EntityProcessCallbackQueue(e);
        break;
    case 1:
        if (arg == 0x46384180) {
            g_pGameState->canPause = 0;
            AddToZOrderList(g_pGameState, new FadeOverlay);
        }
        break;
    }
    return 0;
}
void JoeHeadJoeClearVoice(JoeHead *e) { e->voice = -1; }
void JoeHeadJoeState_Turn(JoeHead *e) {
    e->walking = 0;
    SetEntityFacingDirection(e, 2);
    e->SetTick((TickFn)&JoeHead::Tick);
    e->SetEvent((EventFn)&JoeHead::OnEnd);
    SetEntitySpriteId(e, 0x8A3809F2, 1);
    e->SetQueued((TickFn)&JoeHead::Idle);
}
void JoeHeadJoeState_Hit(JoeHead *e) {
    e->walking = 0;
    e->hurt = 1;
    e->SetTick((TickFn)&JoeHead::Tick);
    e->SetEvent((EventFn)&JoeHead::OnEnd);
    SetEntitySpriteId(e, 0x1A3109B2, 1);
    e->SetQueued((TickFn)&JoeHead::Walk);
}
void JoeHeadJoeClearVoiceAlt(JoeHead *e) { e->voice = -1; }
void JoeHeadJoeState_Attack1(JoeHead *e) {
    e->walking = 0;
    e->SetTick((TickFn)&JoeHead::Tick);
    e->SetEvent((EventFn)&JoeHead::OnEnd);
    SetEntitySpriteId(e, 0x0B081DBB, 1);
    e->SetQueued((TickFn)&JoeHead::Idle);
}
void JoeHeadJoeState_Attack2(JoeHead *e) {
    e->walking = 0;
    e->SetTick((TickFn)&JoeHead::Tick);
    e->SetEvent((EventFn)&JoeHead::OnEnd);
    SetEntitySpriteId(e, 0x0B0811BB, 1);
    e->SetQueued((TickFn)&JoeHead::Idle);
}
/* Joe-Head-Joe's despite the name: Klogg's voice is at 110. */
void KloggDeathCallback(JoeHead *e) {
    e->ctx->visible = 0;
    g_pGameState->f148 = e->level;
    e->gone = 1;
}
}

struct Klogg : Entity {
    u8 p100[4]; u16 timer; u8 level, p107[9]; s32 voice; u8 p114[2]; u16 quiet; /* 104, 106, 110, 116 */
    void Tick() asm("KloggUpdateWithSound");
    void IdleTick() asm("KloggUpdateWithTimer");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("KloggEventHandler");
    s32 OnEnd(u16 ev, s32 arg, Entity *from) asm("EntityCollision_EnemyHitWithCallback");
    void MoveToTarget() asm("KloggMoveToTargetPosition");
    void Throw() asm("KloggSpawnProjectilesCallback");
    void Move() asm("KloggSetMoveState");
    ~Klogg();
};
Klogg::~Klogg() {
    StopSPUVoice(voice);
    voice = -1;
}
extern "C" {
void KloggUpdateWithSound(Klogg *e) {
    UpdateEntitySoundPanning(e, e->voice);
    if (e->quiet) e->quiet--;
    EntityUpdateCallback(e);
}
void KloggUpdateWithTimer(Klogg *e) {
    if (e->timer && --e->timer == 0) EntityProcessCallbackQueue(e);
    KloggUpdateWithSound(e);
}
s32 EntityCollision_EnemyHitWithCallback(Klogg *e, u16 ev, s32 arg, Entity *from) {
    s32 result = e->OnEvent(ev, arg, from);
    if (ev == 2) EntityProcessCallbackQueue(e);
    return result;
}
void KloggSetMoveState(Klogg *e) {
    e->SetRender((TickFn)&Klogg::MoveToTarget);
    e->SetTick((TickFn)&Klogg::Tick);
    e->SetEvent((EventFn)&Klogg::OnEvent);
    SetEntitySpriteId(e, 0x193CA112, 1);
    e->SetQueued((TickFn)&Klogg::Throw);
}
void KloggState_Idle(Klogg *e) {
    e->timer = 180;
    e->SetRender(0);
    e->SetTick((TickFn)&Klogg::IdleTick);
    e->SetEvent((EventFn)&Klogg::OnEvent);
    SetEntitySpriteId(e, 0x193CA112, 1);
    e->SetQueued((TickFn)&Klogg::Move);
}
void KloggState_Hit(Klogg *e) {
    e->SetRender(0);
    e->SetTick((TickFn)&Klogg::Tick);
    e->SetEvent((EventFn)&Klogg::OnEnd);
    SetEntitySpriteId(e, 0x08BC8013, 1);
    e->SetQueued((TickFn)&Klogg::Move);
}
/* Klogg's despite the name. */
void MonkeyMageDeathCallback(Klogg *e) {
    e->ctx->visible = 0;
    g_pGameState->f148 = e->level;
}
}

/* Destructors with nothing of their own to do. */
struct BossKind1 : BossEnemy { ~BossKind1(); };
BossKind1::~BossKind1() { }
struct BossBar : Entity { ~BossBar(); };
BossBar::~BossBar() { }
Staff::~Staff() { }
Sparkle::~Sparkle() { }
struct Emitter : Entity { ~Emitter(); };
Emitter::~Emitter() { }
struct BossKind2 : BossEnemy { ~BossKind2(); };
BossKind2::~BossKind2() { }
extern "C" void func_8004F024(void) { }
extern "C" void func_8004F02C(void) { }

/* EntityBase with its delete operator called, not inlined. */
struct Plain {
    u8 p00[0x18];
    void operator delete(void *p, unsigned n);
    virtual ~Plain();
};
Plain::~Plain() { }
void Plain::operator delete(void *p, unsigned n) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
