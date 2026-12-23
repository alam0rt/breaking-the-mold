/*
 * The pickups, checkpoint flags and hamsters: how they are made, what taking
 * one does, and their destructors. pickups.cc and pickups_made.cc have the rest;
 * in the original it is all one file.
 *
 * @symbol __6EntityUisssUc                 InitEntitySprite
 * @symbol __6EntityPUisss                  InitEntityWithSprite
 * @symbol _._6Entity                       DestroyEntityAndFreeMemory
 * @symbol _vt.10EntityBase                 D_80010890
 * @symbol _vt.6Pickup                      D_80010870
 * @symbol _._10BurstDecor                  DestroyBoxClay
 * @symbol __6PickupP8SpawnDefUiUcUc        InitPathDecorEntity
 * @symbol __6PickupP8SpawnDefPUiUc         InitPathDecorEntityWithSprite
 * @symbol __6PickupssUiUc                  InitPathDecorNoData
 * @symbol __6PickupssPUi                   InitPathDecorNoDataWithSprite
 * @symbol _vt.11GreenBullet                D_80010850
 * @symbol __11GreenBulletP8SpawnDef        InitGreenBulletsCollectible
 * @symbol _vt.10YellowBird                 D_80010810
 * @symbol __10YellowBirdP8SpawnDef         InitYellowBirdCollectible
 * @symbol _vt.9ExtraLife                   D_800107B0
 * @symbol __9ExtraLifeP8SpawnDef           InitExtraLifeCollectible
 * @symbol _vt.11PhoenixHand                D_80010790
 * @symbol __11PhoenixHandP8SpawnDef        InitPhoenixHandCollectible
 * @symbol _vt.6Shrink                      D_80010730
 * @symbol __6ShrinkP8SpawnDef              InitShrinkCollectible
 * @symbol _vt.4Grow                        D_80010710
 * @symbol __4GrowP8SpawnDef                InitGrowCollectible
 * @symbol _vt.8Icon1970                    D_800106F0
 * @symbol __8Icon1970P8SpawnDef            Init1970IconEntity
 * @symbol _vt.7SwirlyQ                     D_800106D0
 * @symbol __7SwirlyQP8SpawnDef             InitSwirlyQCollectible
 * @symbol _vt.11SuperWillie                D_800106B0
 * @symbol __11SuperWillieP8SpawnDef        InitSuperWillieCollectible
 * @symbol _vt.10HaloPickup                     D_80010830
 * @symbol _._10HaloPickup                      DestroyHaloPickup
 * @symbol _vt.5Plain                       D_80010890
 * @symbol _._5Plain                        DestroyPickupEntityBase
 * @symbol __dl__5PlainPvUi                 FreeEntityNoTeardown_80030cdc
 * @symbol _._9TouchDeco                    DestroyInteractiveDecor
 * @symbol _._7Hamster                      DestroyHamsterCollectible
 * @symbol _._11SuperWillie                 DestroySuperWillieCollectible
 * @symbol _._7SwirlyQ                      DestroySwirlyQCollectible
 * @symbol _._8Icon1970                     Destroy1970IconCollectible
 * @symbol _._4Grow                         DestroyGrowCollectible
 * @symbol _._6Shrink                       DestroyShrinkCollectible
 * @symbol _._11EnemaPickup                 DestroyUniverseEnemaCollectible
 * @symbol _._9PhartHead                    DestroyPhartHeadCollectible
 * @symbol _._11PhoenixHand                 DestroyPhoenixHandCollectible
 * @symbol _._9ExtraLife                    DestroyExtraLifeCollectible
 * @symbol _._14CheckpointFlag              DestroyCheckpointFlag
 * @symbol _._10ClayPickup                  DestroyClayPickup
 * @symbol _._10YellowBird                  DestroyYellowBirdCollectible
 * @symbol _._11GreenBullet                 DestroyGreenBulletsCollectible
 * @symbol _._6Pickup                       DestroyPickup
 * @const DecorPlaySoundAndAnimate D_800A59D8
 */
#include "game.hh"
#include "Game/entity_events.h"
#include "pickup.hh"
#include "asset_names.hh"

extern "C" {
void InterpolateTimedPathPosition(u16 *along, Point *out, Point *points, s16 count, s32 unused);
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

/* Vanishes in a burst; made in pickups_made.cc. */
struct BurstDecor : Pickup { ~BurstDecor(); };
BurstDecor::~BurstDecor() { }

s32 Pickup::OnTouch(u16 ev, s32 arg, Entity *from) { return TouchEvent(ev); }
s32 Pickup::OnTouchOrEnd(u16 ev, s32 arg, Entity *from) {
    s32 result = TouchEvent(ev);
    if (ev == EVT_ANIM_END) ProcessQueue();
    return result;
}
void Pickup::FollowPath() {
    Point at;
    along++;
    InterpolateTimedPathPosition(&along, &at, points, count, 8);
    x = home.x + at.x;
    y = home.y + at.y;
}

struct GreenBullet : Pickup {
    GreenBullet(SpawnDef *d);
    ~GreenBullet();
    void Wait() asm("CollectibleGreenBulletsTickCallback");
};
GreenBullet::GreenBullet(SpawnDef *d) : Pickup(d, SPR_OBJECT_BALL_SHOOT, 1, 0) {
    SetTick((TickFn)&GreenBullet::Wait);
    ctx->SetBlend(1);
}
GreenBullet::~GreenBullet() { }
void GreenBullet::Wait() {
    Pickup::Tick();
    if (taken || CheckEntityBoxCollision(this, 2)) {
        AddGreenBullets(g_pPlayerState, 1);
        FlyTo(0x98, 0x16, 1);
        PlayEntityPositionSound(this, FX_PICKUP_BULLET);
    }
}

/* Drawn as a ring instead of a sprite; made in pickups_made.cc. */
struct HaloPickup : Pickup { void *ring; u8 done; ~HaloPickup(); void WaitForRing() asm("func_8002D978"); }; /* 120, 124 */
HaloPickup::~HaloPickup() {
    RemoveFromRenderList(g_pGameState, ring);
    FreeFromHeap(g_pBlbHeapBase, ring, 0, 0);
}
void HaloPickup::WaitForRing() { if (done) g_pGameState->Send(EVT_GAME_NOTIFY, 0, this); }

struct YellowBird : Pickup {
    YellowBird(SpawnDef *d);
    ~YellowBird();
    void Wait() asm("CollectibleYellowBirdTickCallback");
};
YellowBird::YellowBird(SpawnDef *d) : Pickup(d, SPR_OBJECT_FLIGHTY_BIRD_FLY, 0, 0) {
    SetTick((TickFn)&YellowBird::Wait);
}
YellowBird::~YellowBird() { }

struct ClayPickup : Pickup {
    ~ClayPickup();
    void Wait() asm("CollectibleClaySingleTickCallback");
};
ClayPickup::~ClayPickup() { }
void ClayPickup::Wait() {
    Pickup::Tick();
    if (taken || CheckEntityBoxCollision(this, 2)) {
        AddPlayerOrbs(g_pPlayerState, 1);
        FlyTo(0x18, 0x16, 1);
        PlayEntityPositionSound(this, FX_PICKUP_OBJECT);
    }
}

struct CheckpointFlag : Pickup {
    ~CheckpointFlag();
    void Wait() asm("CheckpointSwampTickCallback");
    void Unchecked() asm("CheckpointFlagState_Unchecked");
    void Checked() asm("CheckpointFlagState_Checked");
    void CheckFirst() asm("CheckpointFlagState_CheckFirst");
    void CheckAgain() asm("CheckpointFlagState_CheckAgain");
};
CheckpointFlag::~CheckpointFlag() { }
void CheckpointFlag::Unchecked() {
    SetTick((TickFn)&CheckpointFlag::Wait);
    SetEvent(0);
    SetEntitySpriteId(this, SPR_OBJECT_FLAG_UNCHECKED, 1);
}
void CheckpointFlag::Checked() {
    SetTick((TickFn)&CheckpointFlag::Wait);
    SetEntitySpriteId(this, SPR_OBJECT_FLAG_CHECKED, 1);
}
void CheckpointFlag::CheckFirst() {
    SetTick((TickFn)&CheckpointFlag::Tick);
    SetEvent((EventFn)&CheckpointFlag::OnTouchOrEnd);
    SetEntitySpriteId(this, SPR_OBJECT_FLAG_CHECK_ONCE, 1);
    SetQueued((TickFn)&CheckpointFlag::Checked);
}
void CheckpointFlag::CheckAgain() {
    SetTick((TickFn)&CheckpointFlag::Tick);
    SetEvent((EventFn)&CheckpointFlag::OnTouchOrEnd);
    SetEntitySpriteId(this, SPR_OBJECT_FLAG_CHECK_AGAIN, 1);
    SetQueued((TickFn)&CheckpointFlag::Checked);
}

struct ExtraLife : Pickup {
    ExtraLife(SpawnDef *d);
    ~ExtraLife();
    void Wait() asm("CollectibleExtraLifeTickCallback");
};
ExtraLife::ExtraLife(SpawnDef *d) : Pickup(d, SPR_PREFIX_ONE_UP, 1, 0) {
    SetTick((TickFn)&ExtraLife::Wait);
    pF6 = 0;
    ctx->f37 = 0;
}
ExtraLife::~ExtraLife() { }
void ExtraLife::Wait() {
    Pickup::Tick();
    if (taken || CheckEntityBoxCollision(this, 2)) {
        spawn->type = 7;
        AddPlayerLives(g_pPlayerState, 1);
        FlyTo(0x118, 0xF, 1);
        PlayEntityPositionSound(this, FX_PICKUP_ONE_UP);
    }
}

struct PhoenixHand : Pickup {
    PhoenixHand(SpawnDef *d);
    ~PhoenixHand();
    void Wait() asm("CollectiblePhoenixHandTickCallback");
};
PhoenixHand::PhoenixHand(SpawnDef *d) : Pickup(d, SPR_PROJECTILE_PHOENIX_FLY, 1, 0) {
    SetSize(0x8000);
    SetTick((TickFn)&PhoenixHand::Wait);
}
PhoenixHand::~PhoenixHand() { }
void PhoenixHand::Wait() {
    Pickup::Tick();
    if (taken || CheckEntityBoxCollision(this, 2)) {
        spawn->type = 7;
        AddPhoenixHands(g_pPlayerState, 1);
        FlyTo(0x18, 0xC8, 1);
        PlayEntityPositionSound(this, FX_PICKUP_PHOENIX);
    }
}

struct Shrink : Pickup {
    Shrink(SpawnDef *d);
    ~Shrink();
    void Wait() asm("CollectibleShrinkTickCallback");
};
Shrink::Shrink(SpawnDef *d) : Pickup(d, SPR_PREFIX_SHRINK, 0, 0) {
    p70 = 1;
    SetTick((TickFn)&Shrink::Wait);
}
Shrink::~Shrink() { }

struct Grow : Pickup {
    Grow(SpawnDef *d);
    ~Grow();
    void Wait() asm("CollectibleGrowTickCallback");
};
Grow::Grow(SpawnDef *d) : Pickup(d, SPR_PREFIX_GROW, 0, 0) {
    p70 = 1;
    SetTick((TickFn)&Grow::Wait);
}
Grow::~Grow() { }

struct Icon1970 : Pickup {
    Icon1970(SpawnDef *d);
    ~Icon1970();
    void Wait() asm("Collectible1970IconTickCallback");
};
Icon1970::Icon1970(SpawnDef *d) : Pickup(d, SPR_OBJECT_1970S_LEVEL, 1, 0) {
    SetTick((TickFn)&Icon1970::Wait);
    pF6 = 0;
    ctx->f37 = 0;
}
Icon1970::~Icon1970() { }

struct SwirlyQ : Pickup {
    SwirlyQ(SpawnDef *d);
    ~SwirlyQ();
    void Wait() asm("CollectibleSwirlyQTickCallback");
};
SwirlyQ::SwirlyQ(SpawnDef *d) : Pickup(d, SPR_OBJECT_CURLY_BONUS_EXIT, 1, 0) {
    SetTick((TickFn)&SwirlyQ::Wait);
    pF6 = 0;
    ctx->f37 = 0;
}
SwirlyQ::~SwirlyQ() { }
void SwirlyQ::Wait() {
    Pickup::Tick();
    if (taken || CheckEntityBoxCollision(this, 2)) {
        spawn->type = 7;
        AddSwirlyQs(g_pPlayerState, 1);
        FlyTo(0xD0, 0x1C, 1);
        PlayEntityPositionSound(this, g_pPlayerState->swirlyQs == 3 ? FX_PICKUP_CURLY_03 : FX_PICKUP_CURLY);
    }
}

struct SuperWillie : Pickup {
    SuperWillie(SpawnDef *d);
    ~SuperWillie();
    void Wait() asm("CollectibleSuperWillieTickCallback");
};
SuperWillie::SuperWillie(SpawnDef *d) : Pickup(d, SPR_PREFIX_WILLIE, 1, 0) {
    SetTick((TickFn)&SuperWillie::Wait);
}
SuperWillie::~SuperWillie() { }
void SuperWillie::Wait() {
    Pickup::Tick();
    if (taken || CheckEntityBoxCollision(this, 2)) {
        spawn->type = 7;
        AddSuperWillies(g_pPlayerState, 1);
        FlyTo(0x118, 0x88, 1);
        PlayEntityPositionSound(this, FX_PICKUP_SUPER_WILLIE);
    }
}

/* Waits a random time between blinks. */
struct Hamster : Pickup {
    ~Hamster();
    u8 timer;                               /* 120 */
    void Appear() asm("DecorStartWithRandomTimer");
    void Wait() asm("DecorSetRandomTimer");
};
Hamster::~Hamster() { }
void Hamster::Wait() {
    timer = (rand() & 0x7F) + 0x30;
    SetEntitySpriteId(this, SPR_PREFIX_HAMSTER, 1);
    SetEvent((EventFn)&Hamster::OnTouch);
}
void Hamster::Appear() {
    SetEntitySpriteId(this, SPR_OBJECT_HAMSTER_BLINK, 1);
    SetEvent((EventFn)&Hamster::OnTouchOrEnd);
    SetQueued((TickFn)&Hamster::Wait);
}
/* A present ball: bursts when the player touches it (made in pickups_made.cc). */
struct TouchDeco : Pickup {
    ~TouchDeco();
    void Tick() asm("DecorEntityTickWithCollision");
    void Burst() asm("DecorPlaySoundAndAnimate");
    s32 OnHit(u16 ev, s32 arg, Entity *from) asm("DecorEntityCollisionHandlerExt");
    void Remove() asm("DecorEntityDestroyWithParticles");
};
TouchDeco::~TouchDeco() { }
void TouchDeco::Tick() {
    CollisionCheckWrapper(this, 2, EVT_DAMAGE, 2);
    Pickup::Tick();
    if (taken) EntitySetState(this, (TickFn)&TouchDeco::Burst);
}
void TouchDeco::Burst() {
    PlayEntityPositionSound(this, FX_PICKUP_PRESENT_BALL);
    SetTick((TickFn)&Pickup::Tick);
    SetEvent((EventFn)&TouchDeco::OnHit);
    SetEntitySpriteId(this, SPR_OBJECT_BALL_COLLECT_BURST, 1);
    SetQueued((TickFn)&TouchDeco::Remove);
}

/* Kinds whose other functions are in pickups.cc and pickups_made.cc. */
struct EnemaPickup : Pickup { ~EnemaPickup(); };
EnemaPickup::~EnemaPickup() { }

struct PhartHead : Pickup { ~PhartHead(); };
PhartHead::~PhartHead() { }

/* This file's copies of EntityBase's empty Place() and Flush(). */
extern "C" void func_80030C98(void) { }
extern "C" void func_80030CA0(void) { }

/* EntityBase with its delete operator called, not inlined. */
struct Plain {
    u8 p00[0x18];
    void operator delete(void *p, unsigned n);
    virtual ~Plain();
};
Plain::~Plain() { }
void Plain::operator delete(void *p, unsigned n) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
