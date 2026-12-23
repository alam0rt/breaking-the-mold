/*
 * @symbol __6EntityUisssUc    InitEntitySprite
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol _vt.13HamsterShield D_800114E8
 * @symbol __13HamsterShieldUc InitHamsterShieldEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "shot.hh"

void SpecialBall::Gone() {
    ctx->visible = 0;
    g_pGameState->Send(EV_REMOVE, 0, this);
}
void RoundBall::Hide() {
    ctx->visible = 0;
    g_pGameState->Send(EV_REMOVE, 0, this);
}
void SlideShot::Tick() {
    Update();
    if (CollisionCheckWrapper(this, 2, EV_HURT, 1)) g_pGameState->Send(EV_REMOVE, 0, this);
}
void Snowball::Tick() {
    Update();
    if (IsEntityOffScreen(this)) g_pGameState->Send(EV_REMOVE, 0, this);
    CollisionCheckWrapper(this, 2, EV_HURT, 1);
}


void HamsterShield::Tick() {
    Update();
    if (CollisionCheckWrapper(this, 4, EV_SHOT, 0)) dead = 1;
    if (--life == 0) dead = 1;
    if (dead && !linger) g_pGameState->Send(EV_REMOVE, 0, this);
}

void AimedShot::Move() {
    s32 nx = (x << 16) + xf, ny = (y << 16) + yf;
    nx += vx;
    ny += vy;
    x = nx >> 16;
    y = ny >> 16;
    if (EntityApplyMovementCallbacks(this, x, y)) g_pGameState->Send(EV_REMOVE, 0, this);
    xf = nx;
    yf = ny;
}

s32 HamsterShield::OnEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    if (ev == EV_ANIM_CUE) switch (arg) {
        case 0x24315A00:
            g_pGameState->ChangeDepth(ctx, 0x3E7);
            break;
        case 0x291E04:
            g_pGameState->ChangeDepth(ctx, 0x3E9);
            break;
    }
    return result;
}

/* The three shields are made one after another, on cue. */
s32 HamsterShield::OnMakeEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = OnEvent(ev, arg, from);
    if (ev == EV_ANIM_CUE) switch (arg) {
        case 0x10022C1C:
            g_pGameState->Add(new HamsterShield(0));
            break;
        case 0x1002201C:
            g_pGameState->Add(new HamsterShield(0));
            SetEvent((EventFn)&HamsterShield::OnEvent);
            linger = 0;
            break;
    }
    return result;
}
HamsterShield::HamsterShield(u8 n) : Entity(SPR_PROJECTILE_HAMSTER, 0x3E9, 0xA0, 0x78, 0) {
    allocSize = 0x64;
    dead = 0;
    linger = n;
    life = 0x4B0;
    SetRender((TickFn)&HamsterShield::Follow);
    SetTick((TickFn)&HamsterShield::Tick);
    if (linger) SetEvent((EventFn)&HamsterShield::OnMakeEvent);
    else SetEvent((EventFn)&HamsterShield::OnEvent);
    offX = 0;
    offY = 0;
    Entity *p = g_pGameState->subject;
    if (p->scaleX == 0xC000) SetupEntityScaleCallbacks(this);
    x = Unscale(p->WorldX(), scaleX);
    y = Unscale(p->WorldY(), scaleY) - 0x20;
}
void HamsterShield::Follow() {
    offX += stepDX;
    offY += stepDY;
    stepDX = 0;
    stepDY = 0;
    Entity *p = g_pGameState->subject;
    if (p->flipX) x = Unscale(p->WorldX(), scaleX) - offX;
    else x = Unscale(p->WorldX(), scaleX) + offX;
    y = Unscale(p->WorldY(), scaleY) + offY - 0x20;
}
