/*
 * The Phoenix Hand and the plain shot.
 *
 * @symbol __6EntityUisssUc    InitEntitySprite
 * @symbol __6EntityPUisss     InitEntityWithSprite
 * @symbol __7PhoenixssUci     InitPhoenixHandProjectile
 * @symbol _vt.7Phoenix        D_800115A8
 * @symbol __9PlainShotssUciUi InitScaledEntityWithSprite
 * @symbol _vt.9PlainShot      D_800115C8
 * @const PhoenixHandState_Fly D_800A5C78
 */
#include "game.hh"
#include "events.hh"
#include "shot.hh"
extern "C" { extern u32 D_8009BBE0[]; }
Phoenix::Phoenix(s16 px, s16 py, u8 left, s32 scale) : Entity(D_8009BBE0, 0x4B0, px, py) {
    allocSize = 300;
    flipX = left;
    SetRender((TickFn)&Phoenix::Move);
    SetTick((TickFn)&Phoenix::Tick);
    SetEvent((EventFn)&Phoenix::OnEvent);
    Resize(this, scale);
    target = 0;
    xf = 0;
    yf = 0;
    if (!left) {
        angle = 0x20;
        speed = 4;
    } else {
        angle = 0x60;
        speed = 4;
    }
    turning = 2;
    wander = 10;
    EntitySetState(this, (TickFn)&Phoenix::Fly);
    if (tick) (this->*tick)();
}
void Phoenix::Tick() {
    if (--wander == 0) {
        turning = rand() & 7;
        wander = (rand() & 0x1F) + 0x20;
    }
    EntityUpdateCallback(this);
    if (!target && IsEntityOffScreen(this)) g_pGameState->Send(EV_REMOVE, 0, this);
    Entity *hit = (Entity *)CollisionCheckWrapper(this, 4, EV_SHOT, 0);
    if (hit && hit == target) g_pGameState->Send(EV_REMOVE, 0, this);
}
PlainShot::PlainShot(s16 px, s16 py, u8 left, s32 scale, u32 image) : Entity(image, 0x406, px, py, 0) {
    allocSize = 100;
    SetRender((TickFn)&PlainShot::Move);
    SetTick((TickFn)&PlainShot::Tick);
    SetEntityFacingDirection(this, left);
    Resize(this, scale);
    ctx->SetBlend(1);
    if (tick) (this->*tick)();
}
