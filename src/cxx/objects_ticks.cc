/*
 * Per-frame functions, event handlers and destructors of the placed objects:
 * fire, bubbles, teleporters and text boxes.
 *
 * @const EntityShowAndActivate D_800A5AE8
 * @const HazardActiveState D_800A5B08
 * @const BounceClay_DestroyingState D_800A5B10
 * @symbol __6EntityUisssUc      InitEntitySprite
 * @symbol _._6Entity            DestroyEntityAndFreeMemory
 * @symbol _vt.10EntityBase      D_800111C8
 * @symbol __8FireBallP8SpawnDef InitFireBall
 * @symbol _vt.10Decoration      D_80011068
 * @symbol _._10Decoration       EntityDestroyCallback_Vt80011068
 * @symbol _vt.13TeleporterOut   D_80011088
 * @symbol _._13TeleporterOut    EntityDestroyCallback_Vt80011088
 * @symbol _vt.12TeleporterIn    D_800110A8
 * @symbol _._12TeleporterIn     EntityDestroyCallback_Vt800110A8
 * @symbol _vt.11ElectroBeam     D_800110E8
 * @symbol _._11ElectroBeam      EntityDestroyCallback_Vt800110E8
 * @symbol _vt.8FireWall         D_80011108
 * @symbol _._8FireWall          EntityDestroyCallback_Vt80011108
 * @symbol _vt.6Bubble           D_80011128
 * @symbol _._6Bubble            EntityDestroyCallback_Vt80011128
 * @symbol _vt.9SideBlast        D_80011148
 * @symbol _._9SideBlast         EntityDestroyCallback_Vt80011148
 * @symbol _vt.8FireVent         D_80011168
 * @symbol _._8FireVent          EntityDestroyCallback_Vt80011168
 * @symbol _vt.8FireBall         D_80011188
 * @symbol _._8FireBall          EntityDestroyCallback_Vt80011188
 * @symbol _vt.7TextBox          D_800111A8
 * @symbol _._7TextBox           DestroyEntityWithChildRemoval
 * @symbol _vt.9SoundSpot        D_80011048
 * @symbol _._9SoundSpot         SoundEmitterDestroyCallback
 * @symbol _vt.11DriftSource     D_800110C8
 * @symbol _._11DriftSource      EntityDestroyCallback_Vt800111C8
 * @symbol _vt.5Plain            D_800111C8
 * @symbol _._5Plain             EntityDestroyCallback_Vt800111C8_80045e80
 * @symbol __dl__5PlainPvUi      FreeEntityNoTeardown_80045eb4
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "object.hh"

/* Once the object and its place in the level are both off the screen, let the
   level spawn it again and ask the game to remove it. */
#define REMOVE_OFFSCREEN(e) { \
    s32 off = 0; \
    if ((e)->spawn && IsEntityOffScreen(e)) off = IsEntityOffScreen_EntityLoop(g_pGameState, (e)->spawn) != 0; \
    if (off) { \
        (e)->spawn->flags &= 0xFE; \
        (e)->spawn = 0; \
        g_pGameState->Send(EV_GAME, 0, e); \
    } \
}

TextBox::~TextBox() {
    RemoveEntityFromAllLists(g_pGameState, back);
    back = 0;
}

FireBall::FireBall(SpawnDef *d) : Entity(SPR_OBJECT_FIRE_BALL, 0x3CA, d->x, d->y - 1, 0) {
    allocSize = 0x384;
    spawn = d;
    SetTick((TickFn)&FireBall::WaitTick);
    SetEntitySpriteId(this, SPR_OBJECT_FIRE_BALL, 1);
    SetAnimationTargetFrameIndex(this, 0);
    EntitySetRenderFlags(this, 0);
    ctx->visible = 0;
    ctx->SetBlend(1);
    SetupEntityScaleCallbacks(this);
    mask = 0;
    p70 = 0;
}

extern "C" {
void EntityUpdateWithCollisionWrapper(Entity *e);

/* Flares up every 80 frames. */
void EntityTimedStateSwitchTick(FireBall *e) {
    EntityUpdateCallback(e);
    if ((g_pGameState->frame + e->spawn->group) % 80 < 2) {
        e->ctx->visible = 1;
        e->SetTick((TickFn)&FireBall::BurnTick);
        SetEntitySpriteId(e, SPR_OBJECT_FIRE_BALL, 1);
    }
    e->DropFarAway();
}
void EntityUpdateWithCollisionOffscreen(FireBall *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EV_HURT, 1);
    e->DropFarAway();
}
void CheckAndDisableChildEntityOffscreen(FireBall *e) REMOVE_OFFSCREEN(e)

void EntityConditionalActivateTick(FireVent *e) {
    if ((g_pGameState->frame & 0x7F) == e->spawn->group) EntitySetState(e, (TickFn)&FireVent::Smoke);
    EntityUpdateCallback(e);
    e->DropFarAway();
}
void EntityUpdateWithSpawnDataCheck(FireVent *e) {
    EntityUpdateCallback(e);
    e->DropFarAway();
}
void EntityUpdateWithCollisionSpawnCheck(FireVent *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EV_HURT, 1);
    e->DropFarAway();
}
void CheckAndDisableSpawnDataOffscreen(FireVent *e) REMOVE_OFFSCREEN(e)

s32 EntitySimpleEventPassthrough_V2(Entity *e, u16 ev) {
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
s32 EntityEventTimerCountdownWithGameState(FireVent *e, u16 ev) {
    if (ev == EV_ANIM_END) {
        if (--e->loops == 0) EntityProcessCallbackQueue(e);
        else if (e->spawn->type == 0x22 || e->spawn->type == 0x23 || e->spawn->type == 0x24) g_pGameState->shake = 0x14;
    }
    return 0;
}
void EntityHideAndDisable(FireVent *e) {
    e->ctx->visible = 0;
    EntitySetRenderFlags(e, 0);
    e->SetTick((TickFn)&FireVent::WaitTick);
    e->SetEvent(0);
}
void InitPlatformEntityState(FireVent *e) {
    e->SetTick((TickFn)&FireVent::BurnTick);
    e->SetEvent((EventFn)&FireVent::OnEndEvent);
    SetEntitySpriteId(e, e->images[1], 1);
    SetAnimationLoopFrame(e, 0x20140828);
    e->SetQueued((TickFn)&FireVent::Hide);
}

void PlatformCollisionTickCallback(SideBlast *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EV_HURT, 1);
    e->DropFarAway();
}
void CheckAndDisableSpawnRefOffscreen(SideBlast *e) REMOVE_OFFSCREEN(e)
void PlatformHideAndDisable(SideBlast *e) {
    e->ctx->visible = 0;
    EntitySetRenderFlags(e, 0);
    e->SetTick((TickFn)&SideBlast::WaitTick);
    e->SetEvent(0);
}

void EntityTick_CollisionWithCleanup(Bubble *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EV_HURT, 2);
    e->DropFarAway();
}
void HazardTimerTickCallback(Bubble *e) {
    EntityUpdateCallback(e);
    e->DropFarAway();
    if (e->timer && --e->timer == 0) EntitySetState(e, (TickFn)&Bubble::Grow);
}
void EntityOffScreenChildCleanup(Bubble *e) REMOVE_OFFSCREEN(e)
s32 HazardEventHandler_0x1001(Bubble *e, u16 ev) {
    if (ev == EV_STOMPED) EntitySetState(e, (TickFn)&Bubble::Burst);
    return 0;
}
s32 HazardEventHandler_0x1001_V2(Bubble *e, u16 ev) {
    if (ev == EV_STOMPED) EntitySetState(e, (TickFn)&Bubble::Burst);
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
s32 EntityEventPassthrough_Event2(Entity *e, u16 ev) {
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
void EntityPathMovementUpdate(Bubble *e) {
    Point at;
    e->along++;
    InterpolateTimedPathPosition(&e->along, &at, e->points, e->count, 8);
    e->x = e->home.x + at.x;
    e->y = e->home.y + at.y;
}
void BounceClay_IdleState(Bubble *e) {
    e->SetTick((TickFn)&Bubble::Tick);
    e->SetEvent((EventFn)&Bubble::OnEvent);
    SetEntitySpriteId(e, SPR_OBJECT_BUBBLE_BOUNCE_IDLE, 1);
}
void BounceClay_DestroyingState(Bubble *e) {
    e->timer = 300;
    e->SetTick((TickFn)&Bubble::HiddenTick);
    e->SetEvent((EventFn)&Bubble::OnBurstEvent);
    SetEntitySpriteId(e, SPR_OBJECT_BUBBLE_BOUNCE_BURST, 1);
    e->SetQueued((TickFn)&Bubble::Hide);
}
void BounceClay_HiddenState(Bubble *e) {
    e->SetEvent(0);
    e->SetTick((TickFn)&Bubble::HiddenTick);
    SetEntitySpriteId(e, SPR_OBJECT_BUBBLE_BOUNCE_REGENERATE, 1);
    SetAnimationTargetFrameIndex(e, 0);
    EntitySetRenderFlags(e, 0);
    e->ctx->visible = 0;
}

void TimedEntityTickCallback(FireWall *e) {
    if (e->timer && --e->timer == 0) EntityProcessCallbackQueue(e);
    EntityUpdateCallback(e);
}
void TimedEntityTickCallbackWithCollision(FireWall *e) {
    if (e->timer && --e->timer == 0) EntityProcessCallbackQueue(e);
    EntityUpdateWithCollisionWrapper(e);
}
void EntityUpdateWithCollisionWrapper(Entity *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EV_HURT, 1);
}
s32 SwitchEventHandler_SetGameFlag(FireWall *e, u16 ev) {
    if (ev == EV_ANIM_END && (e->spawn->type == 0x22 || e->spawn->type == 0x23 || e->spawn->type == 0x24)) g_pGameState->shake = 0x14;
    return 0;
}
void EntityIncrementWorldX(Entity *e) { e->x++; }
void EntityHideWithTimer(FireWall *e) {
    e->timer = 30;
    e->ctx->visible = 0;
    EntitySetRenderFlags(e, 0);
    e->SetTick((TickFn)&FireWall::WaitTick);
    e->SetEvent(0);
    e->SetQueued((TickFn)&FireWall::Burn);
}
void InitSwitchMovingState(FireWall *e) {
    e->SetTick((TickFn)&FireWall::MoveTick);
    e->SetRender((TickFn)&FireWall::Drift);
}
s32 TeleporterEventPassthrough_Event2(Entity *e, u16 ev) {
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
void EntityOffscreenParentCleanupTick(Decoration *e) {
    REMOVE_OFFSCREEN(e)
    EntityUpdateCallback(e);
}
}

SoundSpot::~SoundSpot() { StopSPUVoice(voice); }
Decoration::~Decoration() { }
TeleporterOut::~TeleporterOut() { }
TeleporterIn::~TeleporterIn() { }
DriftSource::~DriftSource() { }
ElectroBeam::~ElectroBeam() { }
FireWall::~FireWall() { }
Bubble::~Bubble() { }
SideBlast::~SideBlast() { }
FireVent::~FireVent() { }
FireBall::~FireBall() { }
extern "C" void NopStub_80045e70(void) { }
extern "C" void NopStub_80045e78(void) { }

#include "plain.hh"
