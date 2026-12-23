/*
 * The Monkey Mage and their staff: every state of the fight.
 *
 * @symbol __6EntityUisssUc InitEntitySprite
 * @symbol _._6Entity DestroyEntityAndFreeMemory
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 * @symbol __11FadeOverlay CreateFadeOverlayEntity
 * @symbol __10DeathSmokeG5Point InitBackgroundParticleEmitter
 * @symbol _vt.10DeathSmoke D_80011368
 * @const MonkeyMageLightningState_Hit D_800A5B68
 * @const EntityStopSound D_800A5B88
 */
#include "enemy.hh"
#include "asset_names.hh"
#include "events.hh"
extern "C" {
void SetAnimationLoopFrame(Entity *e, u32 cue);
void SetAnimationSpriteCallback(Entity *e, u32 cue);
extern u32 D_8009BAF8[];
extern u8 D_8009B8C4[], D_8009B878[];
}
/* The smoke that rises from the Mage's body. */
struct DeathSmoke : Entity {
    u8 done, p101[3];                       /* 100 */
    void Tick() asm("ParticleEmitterTickCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntitySetReadyFlag");
    void MovePath() asm("ApplyAnimationPositionOffsets");
    DeathSmoke(Point pos);
    ~DeathSmoke();
};
void DeathSmoke::Tick() {
    if (!(g_pGameState->frame & 7) && frame > 0) {
        Point pos;
        pos.x = x - 5;
        pos.y = y - 0x2F;
        Particle *puff = new Particle(SPR_BOSS_WIZARD_STAR_BURST, pos, 0, 0x10000, 0x3D4, 0);
        AddEntityToSortedRenderList(g_pGameState, puff);
        puff->ctx->SetBlend(1);
    }
    EntityUpdateCallback(this);
    if (done) g_pGameState->Send(EV_GAME, 0, this);
}
DeathSmoke::DeathSmoke(Point pos) : Entity(SPR_BOSS_WIZARD_SCEPTRE_2, 0x3D6, pos.x, pos.y, 0) {
    allocSize = 0x447;
    SetTick((TickFn)&DeathSmoke::Tick);
    SetEvent((EventFn)&DeathSmoke::OnEvent);
    EntitySetRenderFlags(this, 0);
    SetRender((TickFn)&DeathSmoke::MovePath);
    done = 0;
}
/* Beating a boss: leave for the level it was guarding. */
static inline void BossBeaten(GameState *gs, u8 level) {
    gs->bonusLevel = 1;
    gs->bonusTarget = level;
}
struct Staff : Entity {
    u8 count, expired, timer, p103; Entity *skull; s16 homeX, homeY; u8 p10C, p10D; /* 100 .. 10D */
    void Lit() asm("MonkeyMageLightningLightTickCallback");
    void ReadyTick() asm("EntityTickWithReadyCheck");
    void TimerTick() asm("EntityTickWithTimer");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("MonkeyMageLightningEventHandler");
    s32 OnCount(u16 ev, s32 arg, Entity *from) asm("MonkeyMageLightningEventHandlerWithCounter");
    s32 OnComplete(u16 ev, s32 arg, Entity *from) asm("MonkeyMageLightningEventHandlerWithComplete");
    void Idle() asm("MonkeyMageLightningState_Idle");
    void Light() asm("MonkeyMageLightningState_Light");
    void Resume() asm("MonkeyMageLightningState_AttackResume");
    void Hit() asm("MonkeyMageLightningState_Hit");
    void Wait() asm("MonkeyMageLightningState_AttackWait");
    s32 CountDown(u16 ev) {
        s32 result = 0;
        if (ev == EV_ANIM_END && --count == 0) EntityProcessCallbackQueue(this);
        return result;
    }
    void GoHome() {
        SetSize(0x10000);
        x = homeX;
        y = homeY;
    }
};
void Staff::Light() {
    p10D = 2;
    baseScaleY = 0x100000;
    if (skull) {
        x = skull->X() + 0x10;
        y = skull->Y() + 2;
        skull->Send(EV_CLAIM, 0, this);
    }
    timer = 0x1B;
    p10C = 0;
    ctx->visible = 1;
    SetTick((TickFn)&Staff::Lit);
    SetEvent((EventFn)&Staff::OnEvent);
    SetEntitySpriteId(this, SPR_WIZARD_LIGHT, 1);
    SetAnimationTargetFrameIndex(this, 0);
    EntitySetRenderFlags(this, 0);
    SetQueued((TickFn)&Staff::Resume);
}
void Staff::Resume() {
    if (skull) {
        skull->Send(EV_TAKE, 0, this);
        skull = 0;
    }
    GoHome();
    SetTick((TickFn)&Staff::ReadyTick);
    SetEvent((EventFn)&Staff::OnComplete);
    SetEntitySpriteId(this, SPR_BOSS_WIZARD_ATTACK_RESUME_01, 1);
    count = 5;
    SetQueued((TickFn)&Staff::Idle);
}
void Staff::Hit() {
    GoHome();
    SetTick((TickFn)&Staff::ReadyTick);
    SetEvent((EventFn)&Staff::OnComplete);
    SetEntitySpriteId(this, SPR_BOSS_WIZARD_HIT_LIGHTNING_01, 1);
    count = 4;
    SetQueued((TickFn)&Staff::Idle);
}
void Staff::Wait() {
    timer = 0x19;
    SetTick((TickFn)&Staff::TimerTick);
    SetEvent((EventFn)&Staff::OnEvent);
    SetAnimationTargetFrameIndex(this, frame);
    EntitySetRenderFlags(this, 0);
    ctx->visible = 0;
    SetQueued((TickFn)&Staff::Light);
}
s32 Staff::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_STOMPED:
        EntitySetState(this, (TickFn)&Staff::Hit);
        break;
    case EV_TAKE:
        expired = 1;
        break;
    case EV_ANIM_CUE:
        switch ((u32)arg) {
        case 0xB0C10420:
            p10D = 0;
            break;
        case 0x10D86282:
            p10D = 1;
            break;
        }
        break;
    }
    return result;
}
s32 Staff::OnComplete(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(this);
    return result;
}
s32 Staff::OnCount(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END && --count == 0) EntityProcessCallbackQueue(this);
    return result;
}
struct Mage : Foe {
    u8 p10C[4], swings, shielded, open, p113; Entity *skulls[6]; Entity *held; Staff *staff; /* 110 .. 130 */
    struct Shield : Entity { u8 off; } *shield; /* 134 */
    u8 falls, step, steps; void *path; u8 type; s32 voice; /* 138, 13C, 140, 144 */
    void ShowShield() {
        if (open) {
            Shield *s = shield;
            s->ctx->visible = 1;
            s->off = 0;
            EntitySetRenderFlags(s, 1);
            SetAnimationLoopFrame(s, 0x01084280);
            SetAnimationSpriteCallback(s, 0x02421405);
            SetAnimationFrameIndex(s, 0);
            open = 0;
        }
    }
    void Tick() asm("MonkeyMageTickCallback");
    void ShortTick() asm("EntityTickWithShortTimer");
    s32 OnIdle(u16 ev, s32 arg, Entity *from) asm("MonkeyMageIdleEventHandler");
    s32 OnComplete(u16 ev, s32 arg, Entity *from) asm("MonkeyMageEventHandlerWithComplete");
    void MovePath() asm("ApplyAnimationPositionOffsets");
    void Follow() asm("EntityFollowPathTick");
    s16 PlainX(s16 v) asm("GetWorldPositionX");
    s16 PlainY(s16 v) asm("GetWorldPositionY");
    void Idle() asm("MonkeyMageState_Idle");
    void Attack() asm("MonkeyMageState_Attack");
    void Hit() asm("MonkeyMageState_Hit");
    void Recover() asm("MonkeyMageState_HitRecover");
    void Die() asm("MonkeyMageState_Die");
    void Gone() asm("MonkeyMageState_DeathWait");
    void FallFront() asm("MonkeyMageState_FallFront");
    void FallBack() asm("MonkeyMageState_FallBack");
    void End() asm("MonkeyMageState_DeathEnd");
    void StopVoice() asm("EntityStopSound");
    void TakeSkull() asm("EntitySwapChildPointer");
};
void Mage::Tick() {
    UpdateEntitySoundPanning(this, voice);
    EntityUpdateCallback(this);
    if (shielded != 2) CollisionCheckWrapper(this, 2, EV_HURT, shielded);
    if (hit) {
        LetGo();
        Remove();
        gone = 1;
    }
}
void Mage::Idle() {
    if (rand() & 2) PlayEntityPositionSound(this, D_8009BAF8[rand() % 3]);
    if (voice == -1) voice = PlayEntityPositionSound(this, FX_BOSS_WIZARD_IDLE);
    ShowShield();
    swings = 5;
    shielded = 1;
    SetTick((TickFn)&Mage::Tick);
    SetEvent((EventFn)&Mage::OnIdle);
    SetEntitySpriteId(this, SPR_WIZARD_IDLE_01, 1);
    SetQueued((TickFn)&Mage::Attack);
    EntitySetCallback(this, (TickFn)&Mage::StopVoice);
}
void Mage::Attack() {
    ShowShield();
    shielded = 1;
    SetTick((TickFn)&Mage::Tick);
    SetEvent((EventFn)&Mage::OnComplete);
    SetEntitySpriteId(this, SPR_WIZARD_ATTACK_01, 1);
    SetQueued((TickFn)&Mage::Idle);
}
void Mage::Hit() {
    Point pos;
    pos.x = x;
    pos.y = y;
    AddEntityToSortedRenderList(g_pGameState, new Particle(SPR_BOSS_WIZARD_SCEPTRE, pos, 0, 0x10000, 0x3D4, 0));
    open = 0;
    shielded = 2;
    SetTick((TickFn)&Mage::Tick);
    SetEvent((EventFn)&Mage::OnComplete);
    SetEntitySpriteId(this, SPR_WIZARD_HIT_01, 1);
    SetQueued((TickFn)&Mage::Recover);
}
void Mage::Die() {
    BossBeaten(g_pGameState, type);
    mask = 0;
    Point pos;
    pos.x = x;
    pos.y = y;
    AddEntityToSortedRenderList(g_pGameState, new DeathSmoke(pos));
    open = 0;
    shielded = 2;
    SetTick((TickFn)&Mage::Tick);
    SetEvent((EventFn)&Mage::OnComplete);
    SetRender((TickFn)&DeathSmoke::MovePath);
    SetEntitySpriteId(this, SPR_WIZARD_DIE_01, 1);
    falls = 0;
    SetQueued((TickFn)&Mage::Gone);
}
void Mage::FallFront() {
    voice = PlayEntityPositionSound(this, FX_BOSS_WIZARD_FALL_FRONT);
    ChangeRenderZOrder(g_pGameState, ctx, 2000);
    SetSize(0x20000);
    SetXform((CoordFn)&Mage::PlainX);
    SetYform((CoordFn)&Mage::PlainY);
    ctx->visible = 1;
    falls++;
    SetTick((TickFn)&Mage::Tick);
    SetEvent(0);
    SetEntitySpriteId(this, SPR_WIZARD_FALL_02, 1);
    steps = 5;
    step = 0;
    path = D_8009B8C4;
    SetRender((TickFn)&Mage::Follow);
    SetQueued((TickFn)&Mage::Gone);
}
void Mage::FallBack() {
    voice = PlayEntityPositionSound(this, FX_BOSS_WIZARD_FALL_BACK);
    ChangeRenderZOrder(g_pGameState, ctx, 900);
    SetSize(0x10000);
    SetXform((CoordFn)&Mage::PlainX);
    SetYform((CoordFn)&Mage::PlainY);
    ctx->visible = 1;
    falls++;
    SetTick((TickFn)&Mage::Tick);
    SetEvent(0);
    SetEntitySpriteId(this, SPR_WIZARD_FALL_01, 1);
    steps = 19;
    step = 0;
    path = D_8009B878;
    SetRender((TickFn)&Mage::Follow);
    SetQueued((TickFn)&Mage::Gone);
}
void Mage::Gone() {
    ctx->visible = 0;
    SetAnimationTargetFrameIndex(this, frame);
    EntitySetRenderFlags(this, 0);
    *(s16 *)p104 = 20;
    SetTick((TickFn)&Mage::ShortTick);
    SetEvent(0);
    SetRender(0);
    if (falls == 5) {
        g_pGameState->canPause = 0;
        AddToZOrderList(g_pGameState, new FadeOverlay);
    }
    if (falls >= 6) SetQueued((TickFn)&Mage::End);
    else if (falls & 1) SetQueued((TickFn)&Mage::FallBack);
    else SetQueued((TickFn)&Mage::FallFront);
}
/* The skull the staff strikes next: put back the one it has, or take one. */
void Mage::TakeSkull() {
    s16 i;
    if (held) {
        for (i = 0; i < 6; i++) {
            if (skulls[i] == held) {
                skulls[i] = 0;
                break;
            }
        }
    } else {
        held = 0;
        for (i = 0; i < 6; i++) {
            if (skulls[i]) {
                held = skulls[i];
                skulls[i] = 0;
                break;
            }
        }
    }
    if (held) held->active = 1;
    staff->skull = held;
    held = 0;
}
