/*
 * The pickups, checkpoint flags and hamsters: how they are made, what taking
 * one does, and their destructors. pickups.cc and pickups_made.cc have the rest;
 * in the original it is all one file.
 *
 * @symbol __6EntityUisssUc          InitEntitySprite
 * @symbol __6EntityPUisss           InitEntityWithSprite
 * @symbol _._6Entity                DestroyEntityAndFreeMemory
 * @symbol _vt.10EntityBase          D_80010890
 * @symbol _vt.6Pickup               D_80010870
 * @symbol _._8FiveClay              DestroyBoxClay
 * @symbol __6PickupP8SpawnDefUiUcUc InitPathDecorEntity
 * @symbol __6PickupP8SpawnDefPUiUc  InitPathDecorEntityWithSprite
 * @symbol __6PickupssUiUc           InitPathDecorNoData
 * @symbol __6PickupssPUi            InitPathDecorNoDataWithSprite
 * @symbol _vt.11GreenBullet         D_80010850
 * @symbol __11GreenBulletP8SpawnDef InitGreenBulletsCollectible
 * @symbol _vt.10YellowBird          D_80010810
 * @symbol __10YellowBirdP8SpawnDef  InitYellowBirdCollectible
 * @symbol _vt.9ExtraLife            D_800107B0
 * @symbol __9ExtraLifeP8SpawnDef    InitExtraLifeCollectible
 * @symbol _vt.11PhoenixHand         D_80010790
 * @symbol __11PhoenixHandP8SpawnDef InitPhoenixHandCollectible
 * @symbol _vt.6Shrink               D_80010730
 * @symbol __6ShrinkP8SpawnDef       InitShrinkCollectible
 * @symbol _vt.4Grow                 D_80010710
 * @symbol __4GrowP8SpawnDef         InitGrowCollectible
 * @symbol _vt.8Icon1970             D_800106F0
 * @symbol __8Icon1970P8SpawnDef     Init1970IconEntity
 * @symbol _vt.7SwirlyQ              D_800106D0
 * @symbol __7SwirlyQP8SpawnDef      InitSwirlyQCollectible
 * @symbol _vt.11SuperWillie         D_800106B0
 * @symbol __11SuperWillieP8SpawnDef InitSuperWillieCollectible
 * @symbol _vt.10HaloPickup          D_80010830
 * @symbol _._10HaloPickup           DestroyHaloPickup
 * @symbol _vt.5Plain                D_80010890
 * @symbol _._5Plain                 DestroyPickupEntityBase
 * @symbol __dl__5PlainPvUi          FreeEntityNoTeardown_80030cdc
 * @symbol _._11PresentBall          DestroyInteractiveDecor
 * @symbol _._7Hamster               DestroyHamsterCollectible
 * @symbol _._11SuperWillie          DestroySuperWillieCollectible
 * @symbol _._7SwirlyQ               DestroySwirlyQCollectible
 * @symbol _._8Icon1970              Destroy1970IconCollectible
 * @symbol _._4Grow                  DestroyGrowCollectible
 * @symbol _._6Shrink                DestroyShrinkCollectible
 * @symbol _._13UniverseEnema        DestroyUniverseEnemaCollectible
 * @symbol _._9PhartHead             DestroyPhartHeadCollectible
 * @symbol _._11PhoenixHand          DestroyPhoenixHandCollectible
 * @symbol _._9ExtraLife             DestroyExtraLifeCollectible
 * @symbol _._14CheckpointFlag       DestroyCheckpointFlag
 * @symbol _._10ClayPickup           DestroyClayPickup
 * @symbol _._10YellowBird           DestroyYellowBirdCollectible
 * @symbol _._11GreenBullet          DestroyGreenBulletsCollectible
 * @symbol _._6Pickup                DestroyPickup
 * @const DecorPlaySoundAndAnimate D_800A59D8
 */
#include "game.hh"
#include "pickup.hh"
#include "effects.hh"
#include "asset_names.hh"
#include "events.hh"

extern "C" {
void AddGreenBullets(PlayerState *p, u8 n);
void AddPlayerOrbs(PlayerState *p, u8 n);
void AddPlayerLives(PlayerState *p, u8 n);
void AddPhoenixHands(PlayerState *p, u8 n);
void AddSwirlyQs(PlayerState *p, u8 n);
void AddSuperWillies(PlayerState *p, u8 n);
}

Pickup::Pickup(SpawnDef *d, u32 image, u8 flag, u8 fixed) : Entity(image, 0x3DE, d->x, d->y, flag) { Setup(d, fixed); }
Pickup::Pickup(SpawnDef *d, u32 *images, u8 fixed) : Entity(images, 0x3DE, d->x, d->y) { Setup(d, fixed); }
Pickup::Pickup(s16 px, s16 py, u32 image, u8 flag) : Entity(image, 0x3DE, px, py, flag) { Setup(0, 1); }
Pickup::Pickup(s16 px, s16 py, u32 *images) : Entity(images, 0x3DE, px, py) { Setup(0, 1); }
Pickup::~Pickup() { }

FiveClay::~FiveClay() { }

s32 Pickup::OnEvent(u16 ev, s32 arg, Entity *from) { return TakeEvent(ev); }
s32 Pickup::OnEndEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev);
    if (ev == EV_ANIM_END) ProcessQueue();
    return result;
}
void Pickup::FollowPath() {
    Point at;
    along++;
    InterpolateTimedPathPosition(&along, &at, points, count, 8);
    x = home.x + at.x;
    y = home.y + at.y;
}

GreenBullet::GreenBullet(SpawnDef *d) : Pickup(d, SPR_OBJECT_BALL_SHOOT, 1, 0) {
    SetTick((TickFn)&GreenBullet::Tick);
    ctx->SetBlend(1);
}
GreenBullet::~GreenBullet() { }
void GreenBullet::Tick() {
    Pickup::Tick();
    if (taken || CheckEntityBoxCollision(this, 2)) {
        AddGreenBullets(g_pPlayerState, 1);
        FlyTo(0x98, 0x16, 1);
        PlayEntityPositionSound(this, FX_PICKUP_BULLET);
    }
}

HaloPickup::~HaloPickup() {
    g_pGameState->RemoveDrawing(ring);
    FreeFromHeap(g_pBlbHeapBase, ring, 0, 0);
}
void HaloPickup::Flush() { if (done) g_pGameState->Send(EV_REMOVE, 0, this); }

YellowBird::YellowBird(SpawnDef *d) : Pickup(d, SPR_OBJECT_FLIGHTY_BIRD_FLY, 0, 0) {
    SetTick((TickFn)&YellowBird::Tick);
}
YellowBird::~YellowBird() { }

ClayPickup::~ClayPickup() { }
void ClayPickup::Tick() {
    Pickup::Tick();
    if (taken || CheckEntityBoxCollision(this, 2)) {
        AddPlayerOrbs(g_pPlayerState, 1);
        FlyTo(0x18, 0x16, 1);
        PlayEntityPositionSound(this, FX_PICKUP_OBJECT);
    }
}

CheckpointFlag::~CheckpointFlag() { }
void CheckpointFlag::Unchecked() {
    SetTick((TickFn)&CheckpointFlag::Tick);
    SetEvent(0);
    SetEntitySpriteId(this, SPR_OBJECT_FLAG_UNCHECKED, 1);
}
void CheckpointFlag::Checked() {
    SetTick((TickFn)&CheckpointFlag::Tick);
    SetEntitySpriteId(this, SPR_OBJECT_FLAG_CHECKED, 1);
}
void CheckpointFlag::CheckFirst() {
    SetTick((TickFn)&Pickup::Tick);
    SetEvent((EventFn)&CheckpointFlag::OnEndEvent);
    SetEntitySpriteId(this, SPR_OBJECT_FLAG_CHECK_ONCE, 1);
    SetQueued((TickFn)&CheckpointFlag::Checked);
}
void CheckpointFlag::CheckAgain() {
    SetTick((TickFn)&Pickup::Tick);
    SetEvent((EventFn)&CheckpointFlag::OnEndEvent);
    SetEntitySpriteId(this, SPR_OBJECT_FLAG_CHECK_AGAIN, 1);
    SetQueued((TickFn)&CheckpointFlag::Checked);
}

ExtraLife::ExtraLife(SpawnDef *d) : Pickup(d, SPR_PREFIX_ONE_UP, 1, 0) {
    SetTick((TickFn)&ExtraLife::Tick);
    pF6 = 0;
    ctx->seeThrough = 0;
}
ExtraLife::~ExtraLife() { }
void ExtraLife::Tick() {
    Pickup::Tick();
    if (taken || CheckEntityBoxCollision(this, 2)) {
        spawn->type = 7;
        AddPlayerLives(g_pPlayerState, 1);
        FlyTo(0x118, 0xF, 1);
        PlayEntityPositionSound(this, FX_PICKUP_ONE_UP);
    }
}

PhoenixHand::PhoenixHand(SpawnDef *d) : Pickup(d, SPR_PROJECTILE_PHOENIX_FLY, 1, 0) {
    SetSize(0x8000);
    SetTick((TickFn)&PhoenixHand::Tick);
}
PhoenixHand::~PhoenixHand() { }
void PhoenixHand::Tick() {
    Pickup::Tick();
    if (taken || CheckEntityBoxCollision(this, 2)) {
        spawn->type = 7;
        AddPhoenixHands(g_pPlayerState, 1);
        FlyTo(0x18, 0xC8, 1);
        PlayEntityPositionSound(this, FX_PICKUP_PHOENIX);
    }
}

Shrink::Shrink(SpawnDef *d) : Pickup(d, SPR_PREFIX_SHRINK, 0, 0) {
    p70 = 1;
    SetTick((TickFn)&Shrink::Tick);
}
Shrink::~Shrink() { }

Grow::Grow(SpawnDef *d) : Pickup(d, SPR_PREFIX_GROW, 0, 0) {
    p70 = 1;
    SetTick((TickFn)&Grow::Tick);
}
Grow::~Grow() { }

Icon1970::Icon1970(SpawnDef *d) : Pickup(d, SPR_OBJECT_1970S_LEVEL, 1, 0) {
    SetTick((TickFn)&Icon1970::Tick);
    pF6 = 0;
    ctx->seeThrough = 0;
}
Icon1970::~Icon1970() { }

SwirlyQ::SwirlyQ(SpawnDef *d) : Pickup(d, SPR_OBJECT_CURLY_BONUS_EXIT, 1, 0) {
    SetTick((TickFn)&SwirlyQ::Tick);
    pF6 = 0;
    ctx->seeThrough = 0;
}
SwirlyQ::~SwirlyQ() { }
void SwirlyQ::Tick() {
    Pickup::Tick();
    if (taken || CheckEntityBoxCollision(this, 2)) {
        spawn->type = 7;
        AddSwirlyQs(g_pPlayerState, 1);
        FlyTo(0xD0, 0x1C, 1);
        PlayEntityPositionSound(this, g_pPlayerState->swirlyQs == 3 ? FX_PICKUP_CURLY_03 : FX_PICKUP_CURLY);
    }
}

SuperWillie::SuperWillie(SpawnDef *d) : Pickup(d, SPR_PREFIX_WILLIE, 1, 0) {
    SetTick((TickFn)&SuperWillie::Tick);
}
SuperWillie::~SuperWillie() { }
void SuperWillie::Tick() {
    Pickup::Tick();
    if (taken || CheckEntityBoxCollision(this, 2)) {
        spawn->type = 7;
        AddSuperWillies(g_pPlayerState, 1);
        FlyTo(0x118, 0x88, 1);
        PlayEntityPositionSound(this, FX_PICKUP_SUPER_WILLIE);
    }
}

Hamster::~Hamster() { }
void Hamster::Wait() {
    timer = (rand() & 0x7F) + 0x30;
    SetEntitySpriteId(this, SPR_PREFIX_HAMSTER, 1);
    SetEvent((EventFn)&Hamster::OnEvent);
}
void Hamster::Blink() {
    SetEntitySpriteId(this, SPR_OBJECT_HAMSTER_BLINK, 1);
    SetEvent((EventFn)&Hamster::OnEndEvent);
    SetQueued((TickFn)&Hamster::Wait);
}
PresentBall::~PresentBall() { }
void PresentBall::Tick() {
    CollisionCheckWrapper(this, 2, EV_HURT, 2);
    Pickup::Tick();
    if (taken) EntitySetState(this, (TickFn)&PresentBall::Burst);
}
void PresentBall::Burst() {
    PlayEntityPositionSound(this, FX_PICKUP_PRESENT_BALL);
    SetTick((TickFn)&Pickup::Tick);
    SetEvent((EventFn)&PresentBall::OnEndEvent);
    SetEntitySpriteId(this, SPR_OBJECT_BALL_COLLECT_BURST, 1);
    SetQueued((TickFn)&PresentBall::Vanish);
}

UniverseEnema::~UniverseEnema() { }

PhartHead::~PhartHead() { }

/* This file's copies of EntityBase's empty Place() and Flush(). */
extern "C" void func_80030C98(void) { }
extern "C" void func_80030CA0(void) { }

#include "plain.hh"
