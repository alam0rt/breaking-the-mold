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

extern "C" void EntityUpdateWithCollisionWrapper(Entity *e);

/* Flares up every 80 frames. */
void FireBall::WaitTick() {
    Update();
    if ((g_pGameState->frame + spawn->group) % 80 < 2) {
        ctx->visible = 1;
        SetTick((TickFn)&FireBall::BurnTick);
        SetEntitySpriteId(this, SPR_OBJECT_FIRE_BALL, 1);
    }
    DropFarAway();
}
void FireBall::BurnTick() {
    Update();
    CollisionCheckWrapper(this, 2, EV_HURT, 1);
    DropFarAway();
}
extern "C" void CheckAndDisableChildEntityOffscreen(FireBall *e) REMOVE_OFFSCREEN(e)

void FireVent::WaitTick() {
    if ((g_pGameState->frame & 0x7F) == spawn->group) EntitySetState(this, (TickFn)&FireVent::Smoke);
    Update();
    DropFarAway();
}
void FireVent::SmokeTick() {
    Update();
    DropFarAway();
}
void FireVent::BurnTick() {
    Update();
    CollisionCheckWrapper(this, 2, EV_HURT, 1);
    DropFarAway();
}
extern "C" void CheckAndDisableSpawnDataOffscreen(FireVent *e) REMOVE_OFFSCREEN(e)

extern "C" s32 EntitySimpleEventPassthrough_V2(Entity *e, u16 ev) {
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
s32 FireVent::OnBurnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) {
        if (--loops == 0) ProcessQueue();
        else if (spawn->type == 0x22 || spawn->type == 0x23 || spawn->type == 0x24) g_pGameState->shake = 0x14;
    }
    return 0;
}
void FireVent::Hide() {
    ctx->visible = 0;
    EntitySetRenderFlags(this, 0);
    SetTick((TickFn)&FireVent::WaitTick);
    SetEvent(0);
}
void FireVent::GoOut() {
    SetTick((TickFn)&FireVent::BurnTick);
    SetEvent((EventFn)&FireVent::OnEndEvent);
    SetEntitySpriteId(this, images[1], 1);
    SetAnimationLoopFrame(this, 0x20140828);
    SetQueued((TickFn)&FireVent::Hide);
}

void SideBlast::BurnTick() {
    Update();
    CollisionCheckWrapper(this, 2, EV_HURT, 1);
    DropFarAway();
}
extern "C" void CheckAndDisableSpawnRefOffscreen(SideBlast *e) REMOVE_OFFSCREEN(e)
void SideBlast::Hide() {
    ctx->visible = 0;
    EntitySetRenderFlags(this, 0);
    SetTick((TickFn)&SideBlast::WaitTick);
    SetEvent(0);
}

void Bubble::Tick() {
    Update();
    CollisionCheckWrapper(this, 2, EV_HURT, 2);
    DropFarAway();
}
void Bubble::HiddenTick() {
    Update();
    DropFarAway();
    if (timer && --timer == 0) EntitySetState(this, (TickFn)&Bubble::Grow);
}
extern "C" void EntityOffScreenChildCleanup(Bubble *e) REMOVE_OFFSCREEN(e)
s32 Bubble::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_STOMPED) EntitySetState(this, (TickFn)&Bubble::Burst);
    return 0;
}
s32 Bubble::OnGrowEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_STOMPED) EntitySetState(this, (TickFn)&Bubble::Burst);
    if (ev == EV_ANIM_END) ProcessQueue();
    return 0;
}
extern "C" s32 EntityEventPassthrough_Event2(Entity *e, u16 ev) {
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
void Bubble::Follow() {
    Point at;
    along++;
    InterpolateTimedPathPosition(&along, &at, points, count, 8);
    x = home.x + at.x;
    y = home.y + at.y;
}
void Bubble::Idle() {
    SetTick((TickFn)&Bubble::Tick);
    SetEvent((EventFn)&Bubble::OnEvent);
    SetEntitySpriteId(this, SPR_OBJECT_BUBBLE_BOUNCE_IDLE, 1);
}
void Bubble::Burst() {
    timer = 300;
    SetTick((TickFn)&Bubble::HiddenTick);
    SetEvent((EventFn)&Bubble::OnBurstEvent);
    SetEntitySpriteId(this, SPR_OBJECT_BUBBLE_BOUNCE_BURST, 1);
    SetQueued((TickFn)&Bubble::Hide);
}
void Bubble::Hide() {
    SetEvent(0);
    SetTick((TickFn)&Bubble::HiddenTick);
    SetEntitySpriteId(this, SPR_OBJECT_BUBBLE_BOUNCE_REGENERATE, 1);
    SetAnimationTargetFrameIndex(this, 0);
    EntitySetRenderFlags(this, 0);
    ctx->visible = 0;
}

void FireWall::WaitTick() {
    if (timer && --timer == 0) ProcessQueue();
    Update();
}
void FireWall::BurnTick() {
    if (timer && --timer == 0) ProcessQueue();
    MoveTick();
}
extern "C" void EntityUpdateWithCollisionWrapper(Entity *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EV_HURT, 1);
}
s32 FireWall::OnBurnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END && (spawn->type == 0x22 || spawn->type == 0x23 || spawn->type == 0x24)) g_pGameState->shake = 0x14;
    return 0;
}
extern "C" void EntityIncrementWorldX(Entity *e) { e->x++; }
void FireWall::Hide() {
    timer = 30;
    ctx->visible = 0;
    EntitySetRenderFlags(this, 0);
    SetTick((TickFn)&FireWall::WaitTick);
    SetEvent(0);
    SetQueued((TickFn)&FireWall::Burn);
}
void FireWall::Move() {
    SetTick((TickFn)&FireWall::MoveTick);
    SetRender((TickFn)&FireWall::Drift);
}
extern "C" s32 TeleporterEventPassthrough_Event2(Entity *e, u16 ev) {
    if (ev == EV_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
void Decoration::Tick() {
    REMOVE_OFFSCREEN(this)
    Update();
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
