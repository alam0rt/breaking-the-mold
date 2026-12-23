/*
 * The Monkey Mage and their staff: every state of the fight.
 *
 * @symbol __6EntityUisssUc           InitEntitySprite
 * @symbol _._6Entity                 DestroyEntityAndFreeMemory
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 * @symbol __11FadeOverlay            CreateFadeOverlayEntity
 * @symbol __10DeathSmokeG5Point      InitBackgroundParticleEmitter
 * @symbol _vt.10DeathSmoke           D_80011368
 * @const MonkeyMageLightningState_Hit D_800A5B68
 * @const EntityStopSound D_800A5B88
 */
#include "enemy.hh"
#include "asset_names.hh"
#include "events.hh"
#include "boss.hh"
#include "cues.hh"
extern "C" {
extern u32 mageSounds[] asm("D_8009BAF8");
extern Point mageFallPath[] asm("D_8009B8C4"), mageFallBackPath[] asm("D_8009B878");
}
void DeathSmoke::Tick() {
    if (!(g_pGameState->frame & 7) && frame > 0) {
        Point pos;
        pos.x = x - 5;
        pos.y = y - 0x2F;
        Particle *puff = new Particle(SPR_BOSS_WIZARD_STAR_BURST, pos, 0, 0x10000, 0x3D4, 0);
        g_pGameState->Add(puff);
        puff->ctx->SetBlend(1);
    }
    Update();
    if (done) g_pGameState->Send(EV_REMOVE, 0, this);
}
DeathSmoke::DeathSmoke(Point pos) : Entity(SPR_BOSS_WIZARD_SCEPTRE_2, 0x3D6, pos.x, pos.y, 0) {
    allocSize = 0x447;
    SetTick((TickFn)&DeathSmoke::Tick);
    SetEvent((EventFn)&DeathSmoke::OnEvent);
    SetLoops(0);
    SetRender((TickFn)&DeathSmoke::MovePath);
    done = 0;
}
void Staff::Light() {
    harm = 2;
    baseScaleY = 0x100000;
    if (skull) {
        x = skull->X() + 0x10;
        y = skull->Y() + 2;
        skull->Send(EV_CLAIM, 0, this);
    }
    timer = 0x1B;
    fading = 0;
    ctx->visible = 1;
    SetTick((TickFn)&Staff::LightTick);
    SetEvent((EventFn)&Staff::OnEvent);
    SetSprite(SPR_WIZARD_LIGHT, 1);
    SetLastFrame(0);
    SetLoops(0);
    SetQueued((TickFn)&Staff::Resume);
}
void Staff::Resume() {
    if (skull) {
        skull->Send(EV_TAKE, 0, this);
        skull = 0;
    }
    GoHome();
    SetTick((TickFn)&Staff::Tick);
    SetEvent((EventFn)&Staff::OnEndEvent);
    SetSprite(SPR_BOSS_WIZARD_ATTACK_RESUME_01, 1);
    count = 5;
    SetQueued((TickFn)&Staff::Idle);
}
void Staff::Hit() {
    GoHome();
    SetTick((TickFn)&Staff::Tick);
    SetEvent((EventFn)&Staff::OnEndEvent);
    SetSprite(SPR_BOSS_WIZARD_HIT_LIGHTNING_01, 1);
    count = 4;
    SetQueued((TickFn)&Staff::Idle);
}
void Staff::AttackWait() {
    timer = 0x19;
    SetTick((TickFn)&Staff::TimerTick);
    SetEvent((EventFn)&Staff::OnEvent);
    SetLastFrame(frame);
    SetLoops(0);
    ctx->visible = 0;
    SetQueued((TickFn)&Staff::Light);
}
s32 Staff::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_STOMPED:
        SetState((TickFn)&Staff::Hit);
        break;
    case EV_TAKE:
        gone = 1;
        break;
    case EV_ANIM_CUE:
        switch ((u32)arg) {
        case CUE_MAGE_SHIELD_OFF:
            harm = 0;
            break;
        case CUE_MAGE_SHIELD_ON:
            harm = 1;
            break;
        }
        break;
    }
    return result;
}
s32 Staff::OnEndEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
s32 Staff::OnCountEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_END && --count == 0) ProcessQueue();
    return result;
}
void MonkeyMage::Tick() {
    PanVoice(voice);
    Update();
    if (touchHarm != 2) HitBox(2, EV_HURT, touchHarm);
    if (hit) {
        LetGo();
        Remove();
        gone = 1;
    }
}
void MonkeyMage::Idle() {
    if (rand() & 2) Play(mageSounds[rand() % 3]);
    if (voice == -1) voice = Play(FX_BOSS_WIZARD_IDLE);
    CloseShield();
    loops = 5;
    touchHarm = 1;
    SetTick((TickFn)&MonkeyMage::Tick);
    SetEvent((EventFn)&MonkeyMage::OnIdleEvent);
    SetSprite(SPR_WIZARD_IDLE_01, 1);
    SetQueued((TickFn)&MonkeyMage::Attack);
    SetOnExit((TickFn)&MonkeyMage::StopVoice);
}
void MonkeyMage::Attack() {
    CloseShield();
    touchHarm = 1;
    SetTick((TickFn)&MonkeyMage::Tick);
    SetEvent((EventFn)&MonkeyMage::OnEndEvent);
    SetSprite(SPR_WIZARD_ATTACK_01, 1);
    SetQueued((TickFn)&MonkeyMage::Idle);
}
void MonkeyMage::Hit() {
    Point pos;
    pos.x = x;
    pos.y = y;
    g_pGameState->Add(new Particle(SPR_BOSS_WIZARD_SCEPTRE, pos, 0, 0x10000, 0x3D4, 0));
    open = 0;
    touchHarm = 2;
    SetTick((TickFn)&MonkeyMage::Tick);
    SetEvent((EventFn)&MonkeyMage::OnEndEvent);
    SetSprite(SPR_WIZARD_HIT_01, 1);
    SetQueued((TickFn)&MonkeyMage::Recover);
}
void MonkeyMage::Dying() {
    BossBeaten(g_pGameState, level);
    mask = 0;
    Point pos;
    pos.x = x;
    pos.y = y;
    g_pGameState->Add(new DeathSmoke(pos));
    open = 0;
    touchHarm = 2;
    SetTick((TickFn)&MonkeyMage::Tick);
    SetEvent((EventFn)&MonkeyMage::OnEndEvent);
    SetRender((TickFn)&DeathSmoke::MovePath);
    SetSprite(SPR_WIZARD_DIE_01, 1);
    falls = 0;
    SetQueued((TickFn)&MonkeyMage::Gone);
}
void MonkeyMage::FallFront() {
    voice = Play(FX_BOSS_WIZARD_FALL_FRONT);
    g_pGameState->ChangeDepth(ctx, 2000);
    SetSize(0x20000);
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
    ctx->visible = 1;
    falls++;
    SetTick((TickFn)&MonkeyMage::Tick);
    SetEvent(0);
    SetSprite(SPR_WIZARD_FALL_02, 1);
    steps = 5;
    step = 0;
    path = mageFallPath;
    SetRender((TickFn)&MonkeyMage::Follow);
    SetQueued((TickFn)&MonkeyMage::Gone);
}
void MonkeyMage::FallBack() {
    voice = Play(FX_BOSS_WIZARD_FALL_BACK);
    g_pGameState->ChangeDepth(ctx, 900);
    SetSize(0x10000);
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
    ctx->visible = 1;
    falls++;
    SetTick((TickFn)&MonkeyMage::Tick);
    SetEvent(0);
    SetSprite(SPR_WIZARD_FALL_01, 1);
    steps = 19;
    step = 0;
    path = mageFallBackPath;
    SetRender((TickFn)&MonkeyMage::Follow);
    SetQueued((TickFn)&MonkeyMage::Gone);
}
void MonkeyMage::Gone() {
    ctx->visible = 0;
    SetLastFrame(frame);
    SetLoops(0);
    timer = 20;
    SetTick((TickFn)&MonkeyMage::TimerTick);
    SetEvent(0);
    SetRender(0);
    if (falls == 5) {
        g_pGameState->canPause = 0;
        g_pGameState->AddTicking(new FadeOverlay);
    }
    if (falls >= 6) SetQueued((TickFn)&MonkeyMage::Beaten);
    else if (falls & 1) SetQueued((TickFn)&MonkeyMage::FallBack);
    else SetQueued((TickFn)&MonkeyMage::FallFront);
}
/* The skull the staff strikes next: put back the one it has, or take one. */
void MonkeyMage::TakeSkull() {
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
