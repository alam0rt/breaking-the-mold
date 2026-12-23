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

extern "C" s32 EntitySetReadyFlag(Shield *e, u16 ev) {
    if (ev == EV_ANIM_END) e->off = 1;
    return 0;
}
s32 Shield::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END && off) {
        ctx->visible = 0;
        SetAnimationTargetFrameIndex(this, frame);
        EntitySetRenderFlags(this, 0);
    }
    return 0;
}
void Shield::Hide() {
    off = 1;
    SetAnimationTargetFrameIndex(this, -1);
    SetAnimationFrameCallback(this, 0x02421405);
}
void Shield::Show() {
    ctx->visible = 1;
    off = 0;
    EntitySetRenderFlags(this, 1);
    LOOP_BETWEEN_MARKS(this, 0x01084280);
}
void Shield::Glow() { glow = 20; }

void Staff::Tick() {
    Update();
    if (gone) g_pGameState->Send(EV_GAME, 0, this);
}
void Staff::Idle() {
    SetTick((TickFn)&Staff::Tick);
    SetEvent((EventFn)&Staff::OnCountEvent);
    SetEntitySpriteId(this, SPR_BOSS_WIZARD_IDLE_LIGHTNING_01, 1);
    SetQueued((TickFn)&Staff::Attack);
}
void Staff::Attack() {
    SetTick((TickFn)&Staff::Tick);
    SetEvent((EventFn)&Staff::OnEndEvent);
    SetEntitySpriteId(this, SPR_BOSS_WIZARD_ATTACK_LIGHTNING_01, 1);
    SetQueued((TickFn)&Staff::AttackWait);
}

void MonkeyMage::TimerTick() {
    if (timer && --timer == 0) ProcessQueue();
    Update();
}
s32 MonkeyMage::OnEndEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
s32 MonkeyMage::OnIdleEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) {
        touchHarm = 1;
        if (--loops == 0) ProcessQueue();
        else if (loops == 1) shield->Glow();
    }
    return result;
}
void MonkeyMage::Follow() {
    if (step >= steps) {
        ProcessQueue();
        return;
    }
    x = path[step].x;
    y = path[step].y;
    step++;
}
void MonkeyMage::StopVoice() {
    StopSPUVoice(voice);
    voice = -1;
}
void MonkeyMage::Recover() {
    shield->Show();
    Idle();
    touchHarm = 2;
    SetAnimationFrameIndex(this, 8);
}
void MonkeyMage::Beaten() {
    g_pGameState->nextLevel = level;
    ctx->visible = 0;
    SetAnimationActive(this, 0);
    SetTick((TickFn)&MonkeyMage::Tick);
    SetRender(0);
    hit = 1;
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
void GlennYntis::ShotLow() {
    SetEvent((EventFn)&GlennYntis::OnOpenEvent);
    SetTick((TickFn)&GlennYntis::Tick);
    SetEntitySpriteId(this, SPR_BOSS_YNT_AGRO_1, 1);
    LOOP_BETWEEN_MARKS(this, 0x01084280);
    loops = 3;
    SetQueued((TickFn)&GlennYntis::Attacks);
}
void GlennYntis::ShotHigh() {
    voice = PlayEntityPositionSound(this, FX_BOSS_YNT_IDLE_02);
    SetEvent((EventFn)&GlennYntis::OnAttackEvent);
    SetTick((TickFn)&GlennYntis::Tick);
    SetEntitySpriteId(this, SPR_YNT_HIT_1, 1);
    loops = 0;
    repeats = 0;
    SetQueued((TickFn)&GlennYntis::Idle);
    EntitySetCallback(this, (TickFn)&GlennYntis::StopHitSound);
}
void GlennYntis::StopHitSound() {
    StopSPUVoice(voice);
    voice = -1;
}
void GlennYntis::Hurt() {
    SetEvent((EventFn)&GlennYntis::OnAttackEvent);
    SetTick((TickFn)&GlennYntis::Tick);
    SetEntitySpriteId(this, SPR_YNT_HIT_2, 1);
    loops = 0;
    repeats = 0;
    SetQueued((TickFn)&GlennYntis::Attacks);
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
void GlennYntis::Beaten() {
    g_pGameState->nextLevel = level;
    ctx->visible = 0;
    SetAnimationActive(this, 0);
    SetTick((TickFn)&GlennYntis::Tick);
    SetRender(0);
    hit = 1;
}

void ShrineyGuard::IdleTick() {
    if (wait && --wait == 0) EntitySetState(this, (TickFn)&ShrineyGuard::NextRoll);
    Tick();
}
void ShrineyGuard::StunTick() {
    if (stun && --stun == 0) {
        open = 0;
        harm = 1;
    }
    Tick();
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
void ShrineyGuard::Stop() {
    open = 1;
    harm = 0;
    SetEntityFacingDirection(this, 2);
    SetEvent((EventFn)&ShrineyGuard::OnLoopEvent);
    loops = 0;
    SetTick((TickFn)&ShrineyGuard::Tick);
    SetEntitySpriteId(this, SPR_SHRINEY_GUARD_READY, 1);
    SetRender(0);
    SetQueued((TickFn)&ShrineyGuard::Choose);
}
void ShrineyGuard::Beaten() {
    g_pGameState->nextLevel = level;
    hit = 1;
}

JoeHeadJoe::~JoeHeadJoe() { voice = -1; }
void JoeHeadJoe::IdleTick() {
    JoeHeadJoeCheckPlayerInAttackRange(this);
    if (wait && --wait == 0) EntitySetState(this, (TickFn)&JoeHeadJoe::PickAttack);
    Tick();
}
s32 JoeHeadJoe::OnEndEvent(u16 ev, u32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
s32 JoeHeadJoe::OnDyingEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case EV_ANIM_END:
        ProcessQueue();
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
void JoeHeadJoe::IdleVoiceOver() { voice = -1; }
extern "C" void JoeHeadJoeState_Turn(JoeHeadJoe *e) {
    e->walking = 0;
    SetEntityFacingDirection(e, 2);
    e->SetTick((TickFn)&JoeHeadJoe::Tick);
    e->SetEvent((EventFn)&JoeHeadJoe::OnEndEvent);
    SetEntitySpriteId(e, SPR_BOSS_JOEHEAD_TURN, 1);
    e->SetQueued((TickFn)&JoeHeadJoe::Idle);
}
void JoeHeadJoe::Hit() {
    walking = 0;
    hurt = 1;
    SetTick((TickFn)&JoeHeadJoe::Tick);
    SetEvent((EventFn)&JoeHeadJoe::OnEndEvent);
    SetEntitySpriteId(this, SPR_BOSS_JOEHEAD_HIT, 1);
    SetQueued((TickFn)&JoeHeadJoe::Walk);
}
void JoeHeadJoe::WalkVoiceOver() { voice = -1; }
void JoeHeadJoe::RollBall() {
    walking = 0;
    SetTick((TickFn)&JoeHeadJoe::Tick);
    SetEvent((EventFn)&JoeHeadJoe::OnEndEvent);
    SetEntitySpriteId(this, SPR_BOSS_JOEHEAD_ATTACK_1, 1);
    SetQueued((TickFn)&JoeHeadJoe::Idle);
}
void JoeHeadJoe::ThrowBall() {
    walking = 0;
    SetTick((TickFn)&JoeHeadJoe::Tick);
    SetEvent((EventFn)&JoeHeadJoe::OnEndEvent);
    SetEntitySpriteId(this, SPR_BOSS_JOEHEAD_ATTACK_2, 1);
    SetQueued((TickFn)&JoeHeadJoe::Idle);
}
/* Joe-Head-Joe's despite the name: Klogg's voice is at 110. */
void JoeHeadJoe::Beaten() {
    ctx->visible = 0;
    g_pGameState->nextLevel = level;
    hit = 1;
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
void Klogg::Idle() {
    timer = 180;
    SetRender(0);
    SetTick((TickFn)&Klogg::IdleTick);
    SetEvent((EventFn)&Klogg::OnEvent);
    SetEntitySpriteId(this, SPR_KLOGG_IDLE_1, 1);
    SetQueued((TickFn)&Klogg::Move);
}
void Klogg::Hit() {
    SetRender(0);
    SetTick((TickFn)&Klogg::Tick);
    SetEvent((EventFn)&Klogg::OnEndEvent);
    SetEntitySpriteId(this, SPR_KLOGG_HIT, 1);
    SetQueued((TickFn)&Klogg::Move);
}
/* Klogg's despite the name. */
void Klogg::Beaten() {
    ctx->visible = 0;
    g_pGameState->nextLevel = level;
}

ShrineyGuard::~ShrineyGuard() { }
BossBar::~BossBar() { }
Staff::~Staff() { }
Shield::~Shield() { }
DeathSmoke::~DeathSmoke() { }
extern "C" void func_8004F024(void) { }
extern "C" void func_8004F02C(void) { }

#include "plain.hh"
