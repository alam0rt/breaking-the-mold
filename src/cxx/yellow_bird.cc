/*
 * The Yellow Bird, which flies behind the player's head.
 *
 * @symbol __6EntityPUisss InitEntityWithSprite
 * @symbol _._6Entity DestroyEntityAndFreeMemory
 * @symbol __10FlyingBirdP6Player CreateYellowBirdEntity
 * @symbol _vt.10FlyingBird D_80011784
 * @const FinnSubState_SetIdleSpriteAndPause D_800A5F64
 */
#include "game.hh"
#include "asset_names.hh"
extern "C" { extern u32 D_8009C3C4[]; void SetAnimationActive(Entity *e, u8 on); }
struct FlyingBird : Entity {
    Player *owner;                          /* 100 */
    s32 vx, vy; u8 p10C, p10D, idle;        /* 104, 108, 10C, 10E */
    FlyingBird(Player *p);
    ~FlyingBird();
    void Near() asm("FinnSubentityFollowWithDistanceCheck");
    void Chase() asm("EntityTick_FollowPlayerWithInterpolation");
    void Rest() asm("FinnSubState_SetIdleSpriteAndPause");
    void Turn() asm("FinnSubState_FaceRightAndAnimate");
    void Flap() asm("FinnSubState_AnimateAndQueueIdle");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("FinnSubEvent_ProcessQueueOnReady");
};
FlyingBird::FlyingBird(Player *p) : Entity(D_8009C3C4, 0x3E7, 0, 0) {
    p10D = 1;
    idle = 1;
    owner = p;
    allocSize = 0x3E9;
    SetTick((TickFn)&FlyingBird::Near);
    SetXform(&Entity::ScaleX);
    SetYform(&Entity::ScaleY);
    if (g_pPlayerState->small) scaleX = 0x8000; else scaleX = g_pGameState->worldScale;
    s32 a = scaleX, b = scaleX, c = scaleX;
    scaleY = a;
    baseScaleX = b;
    baseScaleY = c;
    vx = 0;
    vy = 0;
    xf = 0;
    yf = 0;
    p10C = 0;
    s32 off = owner->flipX ? 0x14 : -0x14;
    x = owner->X() + off;
    Rect box2 = owner->Box();
    s32 ty = owner->Y() + (u16)box2.t;
    ty -= 10;
    y = ty;
    EntitySetState(this, (TickFn)&FlyingBird::Rest);
}
void FlyingBird::Near() {
    s32 off = owner->flipX ? 0x14 : -0x14;
    s16 px = owner->X() + off;
    s32 oy = (u16)owner->Box().t;
    s16 py = owner->Y() + oy - 10;
    s16 dx, dy;
    if (x < px) dx = px - x; else dx = x - px;
    if (py > y) dy = py - y; else dy = y - py;
    if (dx > 30 || dy > 30) SetTick((TickFn)&FlyingBird::Chase);
    SetSize(owner->baseScaleX);
    s32 s = owner->scaleX;
    PlainScaleX() = s;
    PlainScaleY() = s;
    EntityUpdateCallback(this);
}
void FlyingBird::Turn() {
    SetEntityFacingDirection(this, 2);
    SetEvent((EventFn)&FlyingBird::OnEvent);
    SetEntitySpriteId(this, SPR_OBJECT_FLIGHTY_BIRD_TURN, 1);
    if (!idle) SetAnimationActive(this, 0);
    SetQueued((TickFn)&FlyingBird::Rest);
}
void FlyingBird::Flap() {
    SetEvent((EventFn)&FlyingBird::OnEvent);
    SetEntitySpriteId(this, SPR_OBJECT_FLIGHTY_BIRD_LET_GO, 1);
    if (!idle) SetAnimationActive(this, 0);
    SetQueued((TickFn)&FlyingBird::Rest);
}
