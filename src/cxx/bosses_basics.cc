/*
 * The bosses' simpler states, ticks and event handlers, and their destructors.
 *
 * @symbol _._6Entity        DestroyEntityAndFreeMemory
 * @symbol __11FadeOverlay   CreateFadeOverlayEntity
 * @symbol _vt.5Enemy        D_80011388
 * @symbol _vt.10EntityBase  D_800113A8
 * @symbol _vt.10GlennYntis  D_800112C8
 * @symbol _._10GlennYntis   EntityDestructor_WithSPUVoiceStopAndClear
 * @symbol _vt.10JoeHeadJoe  D_80011288
 * @symbol _._10JoeHeadJoe   JoeHeadJoeBossDestructor
 * @symbol _vt.5Klogg        D_80011268
 * @symbol _._5Klogg         KloggDestroyCallback
 * @symbol _._12ShrineyGuard MonkeyMagePartDestroyCallback
 * @symbol _vt.7BossBar      D_800112E8
 * @symbol _._7BossBar       MonkeyMagePlatformDestroyCallback
 * @symbol _vt.5Staff        D_80011328
 * @symbol _._5Staff         MonkeyMageForceFieldDestroyCallback
 * @symbol _vt.6Shield       D_80011348
 * @symbol _._6Shield        MonkeyMageAuxDestroyCallback
 * @symbol _vt.10DeathSmoke  D_80011368
 * @symbol _._10DeathSmoke   MonkeyMageBossPartDestroyCallback
 * @symbol _._5Enemy         MonkeyMageHUDDestroyCallback
 * @symbol _vt.5Plain        D_800113A8
 * @symbol _._5Plain         MonkeyMageSimpleDestroyCallback
 * @symbol __dl__5PlainPvUi  FreeEntityAllocOnly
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
#include "asset_names.hh"
#include "events.hh"
#include "boss.hh"

extern "C" {
void EntitySetRenderFlags(Entity *e, s32 flags);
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


extern "C" {
s32 EntitySetReadyFlag(Shield *e, u16 ev) {
    if (ev == EV_ANIM_END) e->off = 1;
    return 0;
}
s32 BackgroundSparkleContactEventHandler(Shield *e, u16 ev) {
    if (ev == EV_ANIM_END && e->off) {
        e->ctx->visible = 0;
        SetAnimationTargetFrameIndex(e, e->frame);
        EntitySetRenderFlags(e, 0);
    }
    return 0;
}
void InitBackgroundSparkleRevealState(Shield *e) {
    e->off = 1;
    SetAnimationTargetFrameIndex(e, -1);
    SetAnimationFrameCallback(e, 0x02421405);
}
void SetEntityAnimationState(Shield *e) {
    e->ctx->visible = 1;
    e->off = 0;
    EntitySetRenderFlags(e, 1);
    LOOP_BETWEEN_MARKS(e, 0x01084280);
}
void StartBackgroundSparkleFade(Shield *e) { e->glow = 20; }
}

void Staff::Tick() {
    Update();
    if (gone) g_pGameState->Send(EV_GAME, 0, this);
}
extern "C" void MonkeyMageLightningState_Idle(Staff *e) {
    e->SetTick((TickFn)&Staff::Tick);
    e->SetEvent((EventFn)&Staff::OnCountEvent);
    SetEntitySpriteId(e, SPR_BOSS_WIZARD_IDLE_LIGHTNING_01, 1);
    e->SetQueued((TickFn)&Staff::Attack);
}
void Staff::Attack() {
    SetTick((TickFn)&Staff::Tick);
    SetEvent((EventFn)&Staff::OnEndEvent);
    SetEntitySpriteId(this, SPR_BOSS_WIZARD_ATTACK_LIGHTNING_01, 1);
    SetQueued((TickFn)&Staff::AttackWait);
}

extern "C" {
void EntityTickWithShortTimer(MonkeyMage *e) {
    if (e->timer && --e->timer == 0) EntityProcessCallbackQueue(e);
    EntityUpdateCallback(e);
}
s32 MonkeyMageEventHandlerWithComplete(MonkeyMage *e, u16 ev, s32 arg, Entity *from) {
    s32 result = e->OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return result;
}
s32 MonkeyMageIdleEventHandler(MonkeyMage *e, u16 ev, s32 arg, Entity *from) {
    s32 result = e->OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) {
        e->touchHarm = 1;
        if (--e->loops == 0) EntityProcessCallbackQueue(e);
        else if (e->loops == 1) StartBackgroundSparkleFade(e->shield);
    }
    return result;
}
void EntityFollowPathTick(MonkeyMage *e) {
    if (e->step >= e->steps) {
        EntityProcessCallbackQueue(e);
        return;
    }
    e->x = e->path[e->step].x;
    e->y = e->path[e->step].y;
    e->step++;
}
void EntityStopSound(MonkeyMage *e) {
    StopSPUVoice(e->voice);
    e->voice = -1;
}
void MonkeyMageState_HitRecover(MonkeyMage *e) {
    SetEntityAnimationState(e->shield);
    e->Idle();
    e->touchHarm = 2;
    SetAnimationFrameIndex(e, 8);
}
void MonkeyMageState_DeathEnd(MonkeyMage *e) {
    g_pGameState->nextLevel = e->level;
    e->ctx->visible = 0;
    SetAnimationActive(e, 0);
    e->SetTick((TickFn)&MonkeyMage::Tick);
    e->SetRender(0);
    e->hit = 1;
}
}

Enemy::~Enemy() { }

GlennYntis::~GlennYntis() {
    StopSPUVoice(voice);
    voice = -1;
}
void GlennYntis::IdleTick() {
    Tick();
    if (wait && --wait == 0) EntitySetState(this, (TickFn)&GlennYntis::AfterIdle);
}
void GlennYntis::Idle() {
    voice = PlayEntityPositionSound(this, FX_BOSS_YNT_IDLE_01);
    wait = 300;
    SetEvent((EventFn)&GlennYntis::OnIdleEvent);
    SetTick((TickFn)&GlennYntis::IdleTick);
    SetEntitySpriteId(this, SPR_YNT_IDLE_1, 1);
    EntitySetCallback(this, (TickFn)&GlennYntis::StopIdleSound);
}
void GlennYntis::StopIdleSound() {
    StopSPUVoice(voice);
    voice = -1;
}
extern "C" void GlennYntisState_Aggro(GlennYntis *e) {
    e->SetEvent((EventFn)&GlennYntis::OnOpenEvent);
    e->SetTick((TickFn)&GlennYntis::Tick);
    SetEntitySpriteId(e, SPR_BOSS_YNT_AGRO_1, 1);
    LOOP_BETWEEN_MARKS(e, 0x01084280);
    e->loops = 3;
    e->SetQueued((TickFn)&GlennYntis::Attacks);
}
extern "C" void GlennYntisState_Hit1(GlennYntis *e) {
    e->voice = PlayEntityPositionSound(e, FX_BOSS_YNT_IDLE_02);
    e->SetEvent((EventFn)&GlennYntis::OnAttackEvent);
    e->SetTick((TickFn)&GlennYntis::Tick);
    SetEntitySpriteId(e, SPR_YNT_HIT_1, 1);
    e->loops = 0;
    e->repeats = 0;
    e->SetQueued((TickFn)&GlennYntis::Idle);
    EntitySetCallback(e, (TickFn)&GlennYntis::StopHitSound);
}
void GlennYntis::StopHitSound() {
    StopSPUVoice(voice);
    voice = -1;
}
extern "C" void GlennYntisState_Hit2(GlennYntis *e) {
    e->SetEvent((EventFn)&GlennYntis::OnAttackEvent);
    e->SetTick((TickFn)&GlennYntis::Tick);
    SetEntitySpriteId(e, SPR_YNT_HIT_2, 1);
    e->loops = 0;
    e->repeats = 0;
    e->SetQueued((TickFn)&GlennYntis::Attacks);
}
void GlennYntis::Attacks() {
    repeats = 5 - g_pPlayerState->bossHP;
    PickAttack();
    SetQueued((TickFn)&GlennYntis::Idle);
}
void GlennYntis::AfterIdle() {
    repeats = 0;
    PickAttack();
    SetQueued((TickFn)&GlennYntis::Idle);
}
void GlennYntis::PickAttack() {
    u32 r = rand() & 7;
    if (r < 3) EntitySetState(this, (TickFn)&GlennYntis::AttackB);
    else if (r < 6) EntitySetState(this, (TickFn)&GlennYntis::AttackA);
    else EntitySetState(this, (TickFn)&GlennYntis::AttackC);
    SetQueued((TickFn)&GlennYntis::Idle);
}
void GlennYntis::AttackA() {
    SetEvent((EventFn)&GlennYntis::OnAttackEvent);
    SetTick((TickFn)&GlennYntis::Tick);
    SetEntitySpriteId(this, SPR_GLENN_YNTIS_ANIM_A, 1);
    loops = 0;
}
void GlennYntis::AttackB() {
    SetEvent((EventFn)&GlennYntis::OnAttackEvent);
    SetTick((TickFn)&GlennYntis::Tick);
    SetEntitySpriteId(this, SPR_GLENN_YNTIS_ANIM_B, 1);
    loops = 0;
}
void GlennYntis::AttackC() {
    SetEvent((EventFn)&GlennYntis::OnAttackEvent);
    SetTick((TickFn)&GlennYntis::Tick);
    SetEntitySpriteId(this, SPR_GLENN_YNTIS_ANIM_C, 1);
    loops = 0;
}
extern "C" void GlennYntisVictoryCallback(GlennYntis *e) {
    g_pGameState->nextLevel = e->level;
    e->ctx->visible = 0;
    SetAnimationActive(e, 0);
    e->SetTick((TickFn)&GlennYntis::Tick);
    e->SetRender(0);
    e->hit = 1;
}

void ShrineyGuard::IdleTick() {
    if (wait && --wait == 0) EntitySetState(this, (TickFn)&ShrineyGuard::NextRoll);
    Tick();
}
extern "C" void ShrineyGuardStunTickCallback(ShrineyGuard *e) {
    if (e->stun && --e->stun == 0) {
        e->open = 0;
        e->harm = 1;
    }
    EnemyUpdateWithCollisionAndDeath(e);
}
s32 ShrineyGuard::OnLoopEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) {
        if (loops) {
            if (--loops == 0) SetAnimationTargetFrameIndex(this, -1);
        } else ProcessQueue();
    }
    return result;
}
s32 ShrineyGuard::OnRollEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_CUE && arg == 0x01084280) {
        SetRender((TickFn)&ShrineyGuard::Move);
        harm = 1;
        open = 0;
    }
    return result;
}
void ShrineyGuard::Choose() {
    wait = 90;
    if (!(rand() & 1)) WindUp();
    else WindUpTwice();
}
void ShrineyGuard::NextRoll() {
    if (++rolls < 3) EntitySetState(this, (TickFn)&ShrineyGuard::Roll);
    else {
        EntitySetState(this, (TickFn)&ShrineyGuard::Spit);
        rolls = 0;
    }
}
void ShrineyGuard::WindUp() {
    SetEvent((EventFn)&ShrineyGuard::OnEvent);
    SetTick((TickFn)&ShrineyGuard::IdleTick);
    SetEntitySpriteId(this, SPR_SHRINEY_GUARD_WINDUP, 1);
}
void ShrineyGuard::WindUpTwice() {
    SetEvent((EventFn)&ShrineyGuard::OnLoopEvent);
    SetTick((TickFn)&ShrineyGuard::IdleTick);
    SetEntitySpriteId(this, SPR_SHRINEY_GUARD_LOOP_LINK, 1);
    loops = 2;
    LOOP_BETWEEN_MARKS(this, FX_GUM_PIERCE_DN);
    SetQueued((TickFn)&ShrineyGuard::WindUp);
}
void ShrineyGuard::Spit() {
    SetEvent((EventFn)&ShrineyGuard::OnLoopEvent);
    loops = 0;
    SetTick((TickFn)&ShrineyGuard::Tick);
    SetEntitySpriteId(this, SPR_SHRINEY_GUARD_IDLE, 1);
    SetQueued((TickFn)&ShrineyGuard::Choose);
}
void ShrineyGuard::Roll() {
    SetEvent((EventFn)&ShrineyGuard::OnRollEvent);
    SetTick((TickFn)&ShrineyGuard::Tick);
    SetEntitySpriteId(this, SPR_SHRINEY_GUARD_SLAM, 1);
    speed = 0;
    steps = 0;
    LOOP_BETWEEN_MARKS(this, 0x01084280);
}
extern "C" void ShrineyGuardReadyAttackState(ShrineyGuard *e) {
    e->open = 1;
    e->harm = 0;
    SetEntityFacingDirection(e, 2);
    e->SetEvent((EventFn)&ShrineyGuard::OnLoopEvent);
    e->loops = 0;
    e->SetTick((TickFn)&ShrineyGuard::Tick);
    SetEntitySpriteId(e, SPR_SHRINEY_GUARD_READY, 1);
    e->SetRender(0);
    e->SetQueued((TickFn)&ShrineyGuard::Choose);
}
extern "C" void ShrineyGuardDeathCallback(ShrineyGuard *e) {
    g_pGameState->nextLevel = e->level;
    e->hit = 1;
}

JoeHeadJoe::~JoeHeadJoe() { voice = -1; }
extern "C" void JoeHeadJoe_CheckAttackAndUpdate(JoeHeadJoe *e) {
    JoeHeadJoeCheckPlayerInAttackRange(e);
    if (e->wait && --e->wait == 0) EntitySetState(e, (TickFn)&JoeHeadJoe::PickAttack);
    JoeHeadJoeUpdateWithCollisionCheck(e);
}
s32 JoeHeadJoe::OnEndEvent(u16 ev, u32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
extern "C" s32 JoeHeadJoeDeathEventHandler(JoeHeadJoe *e, u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case EV_ANIM_END:
        EntityProcessCallbackQueue(e);
        break;
    case EV_ANIM_CUE:
        if (arg == 0x46384180) {
            g_pGameState->canPause = 0;
            AddToZOrderList(g_pGameState, new FadeOverlay);
        }
        break;
    }
    return 0;
}
extern "C" void JoeHeadJoeClearVoice(JoeHeadJoe *e) { e->voice = -1; }
extern "C" void JoeHeadJoeState_Turn(JoeHeadJoe *e) {
    e->walking = 0;
    SetEntityFacingDirection(e, 2);
    e->SetTick((TickFn)&JoeHeadJoe::Tick);
    e->SetEvent((EventFn)&JoeHeadJoe::OnEndEvent);
    SetEntitySpriteId(e, SPR_BOSS_JOEHEAD_TURN, 1);
    e->SetQueued((TickFn)&JoeHeadJoe::Idle);
}
extern "C" void JoeHeadJoeState_Hit(JoeHeadJoe *e) {
    e->walking = 0;
    e->hurt = 1;
    e->SetTick((TickFn)&JoeHeadJoe::Tick);
    e->SetEvent((EventFn)&JoeHeadJoe::OnEndEvent);
    SetEntitySpriteId(e, SPR_BOSS_JOEHEAD_HIT, 1);
    e->SetQueued((TickFn)&JoeHeadJoe::Walk);
}
extern "C" void JoeHeadJoeClearVoiceAlt(JoeHeadJoe *e) { e->voice = -1; }
extern "C" void JoeHeadJoeState_Attack1(JoeHeadJoe *e) {
    e->walking = 0;
    e->SetTick((TickFn)&JoeHeadJoe::Tick);
    e->SetEvent((EventFn)&JoeHeadJoe::OnEndEvent);
    SetEntitySpriteId(e, SPR_BOSS_JOEHEAD_ATTACK_1, 1);
    e->SetQueued((TickFn)&JoeHeadJoe::Idle);
}
extern "C" void JoeHeadJoeState_Attack2(JoeHeadJoe *e) {
    e->walking = 0;
    e->SetTick((TickFn)&JoeHeadJoe::Tick);
    e->SetEvent((EventFn)&JoeHeadJoe::OnEndEvent);
    SetEntitySpriteId(e, SPR_BOSS_JOEHEAD_ATTACK_2, 1);
    e->SetQueued((TickFn)&JoeHeadJoe::Idle);
}
/* Joe-Head-Joe's despite the name: Klogg's voice is at 110. */
extern "C" void KloggDeathCallback(JoeHeadJoe *e) {
    e->ctx->visible = 0;
    g_pGameState->nextLevel = e->level;
    e->hit = 1;
}

Klogg::~Klogg() {
    StopSPUVoice(voice);
    voice = -1;
}
void Klogg::Tick() {
    UpdateEntitySoundPanning(this, voice);
    if (quiet) quiet--;
    Update();
}
void Klogg::IdleTick() {
    if (timer && --timer == 0) ProcessQueue();
    Tick();
}
s32 Klogg::OnEndEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
void Klogg::Move() {
    SetRender((TickFn)&Klogg::MoveToTarget);
    SetTick((TickFn)&Klogg::Tick);
    SetEvent((EventFn)&Klogg::OnEvent);
    SetEntitySpriteId(this, SPR_KLOGG_IDLE_1, 1);
    SetQueued((TickFn)&Klogg::Throw);
}
extern "C" void KloggState_Idle(Klogg *e) {
    e->timer = 180;
    e->SetRender(0);
    e->SetTick((TickFn)&Klogg::IdleTick);
    e->SetEvent((EventFn)&Klogg::OnEvent);
    SetEntitySpriteId(e, SPR_KLOGG_IDLE_1, 1);
    e->SetQueued((TickFn)&Klogg::Move);
}
extern "C" void KloggState_Hit(Klogg *e) {
    e->SetRender(0);
    e->SetTick((TickFn)&Klogg::Tick);
    e->SetEvent((EventFn)&Klogg::OnEndEvent);
    SetEntitySpriteId(e, SPR_KLOGG_HIT, 1);
    e->SetQueued((TickFn)&Klogg::Move);
}
/* Klogg's despite the name. */
extern "C" void MonkeyMageDeathCallback(Klogg *e) {
    e->ctx->visible = 0;
    g_pGameState->nextLevel = e->level;
}

ShrineyGuard::~ShrineyGuard() { }
BossBar::~BossBar() { }
Staff::~Staff() { }
Shield::~Shield() { }
DeathSmoke::~DeathSmoke() { }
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
