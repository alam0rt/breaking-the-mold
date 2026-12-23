/*
 * @symbol __6EntityUisssUc     InitEntitySprite
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol _vt.13HamsterShield D_800114E8
 * @symbol __13HamsterShieldUc InitHamsterShieldEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"

extern "C" {
void JoeHeadJoeClearChildFlag(Entity *e) {
    e->ctx->visible = 0;
    g_pGameState->Send(EV_GAME, 0, e);
}
void JoeHeadJoeState_HideAndNotifyGameState(Entity *e) {
    e->ctx->visible = 0;
    g_pGameState->Send(EV_GAME, 0, e);
}
void EntityTickCollisionNotify(Entity *e) {
    EntityUpdateCallback(e);
    if (CollisionCheckWrapper(e, 2, EV_HURT, 1)) g_pGameState->Send(EV_GAME, 0, e);
}
void ProjectileEntityTick(Entity *e) {
    EntityUpdateCallback(e);
    if (IsEntityOffScreen(e)) g_pGameState->Send(EV_GAME, 0, e);
    CollisionCheckWrapper(e, 2, EV_HURT, 1);
}
}

/* Circles the player until its time runs out. */
struct HamsterShield : Entity {
    u8 linger, p101; s16 offX, offY; u16 life; u8 dead;
    HamsterShield(u8 n);
    void Follow() asm("HudFollowPlayerPosition");
    void Tick() asm("ProjectileTickWithLifetime");
    s32 OnEventA(u16 ev, s32 arg, Entity *from) asm("ProjectileKeyframeEventHandler");
    s32 OnEventB(u16 ev, s32 arg, Entity *from) asm("ProjectileZOrderCallback");
};
struct MovingShot : Entity { s32 vx, vy; };                 /* 100, 104: 16.16 */


extern "C" {
void ProjectileTickWithLifetime(HamsterShield *e) {
    EntityUpdateCallback(e);
    if (CollisionCheckWrapper(e, 4, EV_SHOT, 0)) e->dead = 1;
    if (--e->life == 0) e->dead = 1;
    if (e->dead && !e->linger) g_pGameState->Send(EV_GAME, 0, e);
}

void ProjectileApplyVelocity(MovingShot *e) {
    s32 nx = (e->x << 16) + e->xf, ny = (e->y << 16) + e->yf;
    nx += e->vx;
    ny += e->vy;
    e->x = nx >> 16;
    e->y = ny >> 16;
    if (EntityApplyMovementCallbacks(e, e->x, e->y)) g_pGameState->Send(EV_GAME, 0, e);
    e->xf = nx;
    e->yf = ny;
}

s32 ProjectileZOrderCallback(Entity *e, u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    if (ev == EV_ANIM_CUE) switch (arg) {
        case 0x24315A00:
            ChangeRenderZOrder(g_pGameState, e->ctx, 0x3E7);
            break;
        case 0x291E04:
            ChangeRenderZOrder(g_pGameState, e->ctx, 0x3E9);
            break;
    }
    return result;
}
}

/* The three shields are made one after another, on cue. */
s32 HamsterShield::OnEventA(u16 ev, s32 arg, Entity *from) {
    s32 result = ProjectileZOrderCallback(this, ev, arg, from);
    if (ev == EV_ANIM_CUE) switch (arg) {
        case 0x10022C1C:
            AddEntityToSortedRenderList(g_pGameState, new HamsterShield(0));
            break;
        case 0x1002201C:
            AddEntityToSortedRenderList(g_pGameState, new HamsterShield(0));
            SetEvent((EventFn)&HamsterShield::OnEventB);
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
    if (linger) SetEvent((EventFn)&HamsterShield::OnEventA);
    else SetEvent((EventFn)&HamsterShield::OnEventB);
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
