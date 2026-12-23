/*
 * The pickups, checkpoint flags and hamsters: how they are made, what taking
 * one does, and their destructors.
 *
 * @symbol __6EntityUisssUc                 InitEntitySprite
 * @symbol __6EntityPUisss                  InitEntityWithSprite
 * @symbol _._6Entity                       DestroyEntityAndFreeMemory
 * @symbol _vt.10EntityBase                 D_80010890
 * @symbol _vt.10PathPickup                 D_80010870
 * @symbol _._10PathPickup                  DestroyBoxClay
 * @symbol __10PathPickupP8SpawnDefUiUcUc   InitPathDecorEntity
 * @symbol __10PathPickupP8SpawnDefPUiUc    InitPathDecorEntityWithSprite
 * @symbol __10PathPickupssUiUc             InitPathDecorNoData
 * @symbol __10PathPickupssPUi              InitPathDecorNoDataWithSprite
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
 * @symbol _vt.7HudIcon                     D_80010830
 * @symbol _._7HudIcon                      DestroyHaloPickup
 * @symbol _vt.5Plain                       D_80010890
 * @symbol _._5Plain                        DestroyPickupEntityBase
 * @symbol __dl__5PlainPvUi                 FreeEntityNoTeardown_80030cdc
 * @symbol _._6Kind01                       DestroyInteractiveDecor
 * @symbol _._6Kind02                       DestroyHamsterCollectible
 * @symbol _._6Kind03                       DestroySuperWillieCollectible
 * @symbol _._6Kind04                       DestroySwirlyQCollectible
 * @symbol _._6Kind05                       Destroy1970IconCollectible
 * @symbol _._6Kind06                       DestroyGrowCollectible
 * @symbol _._6Kind07                       DestroyShrinkCollectible
 * @symbol _._6Kind08                       DestroyUniverseEnemaCollectible
 * @symbol _._6Kind09                       DestroyPhartHeadCollectible
 * @symbol _._6Kind10                       DestroyPhoenixHandCollectible
 * @symbol _._6Kind11                       DestroyExtraLifeCollectible
 * @symbol _._6Kind12                       DestroyCheckpointFlag
 * @symbol _._6Kind13                       DestroyClayPickup
 * @symbol _._6Kind14                       DestroyYellowBirdCollectible
 * @symbol _._6Kind15                       DestroyGreenBulletsCollectible
 * @symbol _._6Kind16                       DestroyPickup
 * @const DecorPlaySoundAndAnimate D_800A59D8
 */
#include "game.hh"
#include "asset_names.hh"

extern "C" {
void InterpolateTimedPathPosition(u16 *time, Point *out, u8 *path, s16 duration, s32 unused);
void DecorEntityTickWithOffscreenCheck(Entity *e);
void InitDecorEntityWithScreenOffset(Entity *e, s32 dx, s32 dy, s32 flag);
void AddGreenBullets(PlayerState *p, u8 n);
void AddPlayerOrbs(PlayerState *p, u8 n);
void AddPlayerLives(PlayerState *p, u8 n);
void AddPhoenixHands(PlayerState *p, u8 n);
void AddSwirlyQs(PlayerState *p, u8 n);
void AddSuperWillies(PlayerState *p, u8 n);
}

/* A pickup that can follow a path. */
struct PathPickup : Entity {
    SpawnDef *def; Point origin; u8 *path; s16 duration; u16 time; u8 p110[0xD], taken, p11E[2]; /* 100, 104, 108, 10C, 11D */
    void InitPath(SpawnDef *d, u8 fixed) asm("InitPathFollowingDecorEntity");
    void DriftTick() asm("DecorEntityTickWithOffscreenCheck");
    s32 OnTake(u16 ev, s32 arg, Entity *from) asm("EntityCollisionHandler_SpecialTrigger");
    s32 OnTakeOrEnd(u16 ev, s32 arg, Entity *from) asm("EntityCollision_FlagAndDispatch");
    s32 Base(u16 ev) {
        s32 result = 0;
        if (ev == 0x1016) {
            taken = 1;
            mask = 0;
            result = (s32)this;
        }
        return result;
    }
    PathPickup(SpawnDef *d, u32 image, u8 flag, u8 fixed);
    PathPickup(SpawnDef *d, u32 *images, u8 fixed);
    PathPickup(s16 px, s16 py, u32 image, u8 flag);
    PathPickup(s16 px, s16 py, u32 *images);
    ~PathPickup();
};
PathPickup::PathPickup(SpawnDef *d, u32 image, u8 flag, u8 fixed) : Entity(image, 0x3DE, d->x, d->y, flag) { InitPath(d, fixed); }
PathPickup::PathPickup(SpawnDef *d, u32 *images, u8 fixed) : Entity(images, 0x3DE, d->x, d->y) { InitPath(d, fixed); }
PathPickup::PathPickup(s16 px, s16 py, u32 image, u8 flag) : Entity(image, 0x3DE, px, py, flag) { InitPath(0, 1); }
PathPickup::PathPickup(s16 px, s16 py, u32 *images) : Entity(images, 0x3DE, px, py) { InitPath(0, 1); }
PathPickup::~PathPickup() { }

extern "C" {
s32 EntityCollisionHandler_SpecialTrigger(PathPickup *e, u16 ev) { return e->Base(ev); }
s32 EntityCollision_FlagAndDispatch(PathPickup *e, u16 ev) {
    s32 result = e->Base(ev);
    if (ev == 2) EntityProcessCallbackQueue(e);
    return result;
}
void EntityTick_PathFollowUpdate(PathPickup *e) {
    Point at;
    e->time++;
    InterpolateTimedPathPosition(&e->time, &at, e->path, e->duration, 8);
    e->x = e->origin.x + at.x;
    e->y = e->origin.y + at.y;
}
}

struct GreenBullet : PathPickup {
    GreenBullet(SpawnDef *d);
    void Tick() asm("CollectibleGreenBulletsTickCallback");
};
GreenBullet::GreenBullet(SpawnDef *d) : PathPickup(d, SPR_OBJECT_BALL_SHOOT, 1, 0) {
    SetTick((TickFn)&GreenBullet::Tick);
    ctx->SetBlend(1);
}
extern "C" void CollectibleGreenBulletsTickCallback(PathPickup *e) {
    DecorEntityTickWithOffscreenCheck(e);
    if (e->taken || CheckEntityBoxCollision(e, 2)) {
        AddGreenBullets(g_pPlayerState, 1);
        InitDecorEntityWithScreenOffset(e, 0x98, 0x16, 1);
        PlayEntityPositionSound(e, FX_PICKUP_BULLET);
    }
}

/* What a taken pickup becomes: it flies to its place on the HUD. */
struct HudIcon : PathPickup { void *slot; u8 landed; ~HudIcon(); }; /* 120, 124 */
HudIcon::~HudIcon() {
    RemoveFromRenderList(g_pGameState, slot);
    FreeFromHeap(g_pBlbHeapBase, slot, 0, 0);
}
extern "C" void func_8002D978(HudIcon *e) { if (e->landed) g_pGameState->Send(3, 0, e); }

struct YellowBird : PathPickup {
    YellowBird(SpawnDef *d);
    void Tick() asm("CollectibleYellowBirdTickCallback");
};
YellowBird::YellowBird(SpawnDef *d) : PathPickup(d, SPR_OBJECT_FLIGHTY_BIRD_FLY, 0, 0) {
    SetTick((TickFn)&YellowBird::Tick);
}
extern "C" void CollectibleClaySingleTickCallback(PathPickup *e) {
    DecorEntityTickWithOffscreenCheck(e);
    if (e->taken || CheckEntityBoxCollision(e, 2)) {
        AddPlayerOrbs(g_pPlayerState, 1);
        InitDecorEntityWithScreenOffset(e, 0x18, 0x16, 1);
        PlayEntityPositionSound(e, FX_PICKUP_OBJECT);
    }
}

struct CheckpointFlag : PathPickup {
    void Tick() asm("CheckpointSwampTickCallback");
    void Checked() asm("CheckpointFlagState_Checked");
};
extern "C" {
void CheckpointFlagState_Unchecked(CheckpointFlag *e) {
    e->SetTick((TickFn)&CheckpointFlag::Tick);
    e->SetEvent(0);
    SetEntitySpriteId(e, SPR_OBJECT_FLAG_UNCHECKED, 1);
}
void CheckpointFlagState_Checked(CheckpointFlag *e) {
    e->SetTick((TickFn)&CheckpointFlag::Tick);
    SetEntitySpriteId(e, SPR_OBJECT_FLAG_CHECKED, 1);
}
void CheckpointFlagState_CheckFirst(CheckpointFlag *e) {
    e->SetTick((TickFn)&CheckpointFlag::DriftTick);
    e->SetEvent((EventFn)&CheckpointFlag::OnTakeOrEnd);
    SetEntitySpriteId(e, SPR_OBJECT_FLAG_CHECK_ONCE, 1);
    e->SetQueued((TickFn)&CheckpointFlag::Checked);
}
void CheckpointFlagState_CheckAgain(CheckpointFlag *e) {
    e->SetTick((TickFn)&CheckpointFlag::DriftTick);
    e->SetEvent((EventFn)&CheckpointFlag::OnTakeOrEnd);
    SetEntitySpriteId(e, SPR_OBJECT_FLAG_CHECK_AGAIN, 1);
    e->SetQueued((TickFn)&CheckpointFlag::Checked);
}
}

struct ExtraLife : PathPickup {
    ExtraLife(SpawnDef *d);
    void Tick() asm("CollectibleExtraLifeTickCallback");
};
ExtraLife::ExtraLife(SpawnDef *d) : PathPickup(d, SPR_PREFIX_ONE_UP, 1, 0) {
    SetTick((TickFn)&ExtraLife::Tick);
    pF6 = 0;
    ctx->f37 = 0;
}
extern "C" void CollectibleExtraLifeTickCallback(PathPickup *e) {
    DecorEntityTickWithOffscreenCheck(e);
    if (e->taken || CheckEntityBoxCollision(e, 2)) {
        e->def->type = 7;
        AddPlayerLives(g_pPlayerState, 1);
        InitDecorEntityWithScreenOffset(e, 0x118, 0xF, 1);
        PlayEntityPositionSound(e, FX_PICKUP_ONE_UP);
    }
}
struct PhoenixHand : PathPickup {
    PhoenixHand(SpawnDef *d);
    void Tick() asm("CollectiblePhoenixHandTickCallback");
};
PhoenixHand::PhoenixHand(SpawnDef *d) : PathPickup(d, SPR_PROJECTILE_PHOENIX_FLY, 1, 0) {
    SetSize(0x8000);
    SetTick((TickFn)&PhoenixHand::Tick);
}
extern "C" void CollectiblePhoenixHandTickCallback(PathPickup *e) {
    DecorEntityTickWithOffscreenCheck(e);
    if (e->taken || CheckEntityBoxCollision(e, 2)) {
        e->def->type = 7;
        AddPhoenixHands(g_pPlayerState, 1);
        InitDecorEntityWithScreenOffset(e, 0x18, 0xC8, 1);
        PlayEntityPositionSound(e, FX_PICKUP_PHOENIX);
    }
}
struct Shrink : PathPickup {
    Shrink(SpawnDef *d);
    void Tick() asm("CollectibleShrinkTickCallback");
};
Shrink::Shrink(SpawnDef *d) : PathPickup(d, SPR_PREFIX_SHRINK, 0, 0) {
    p70 = 1;
    SetTick((TickFn)&Shrink::Tick);
}
struct Grow : PathPickup {
    Grow(SpawnDef *d);
    void Tick() asm("CollectibleGrowTickCallback");
};
Grow::Grow(SpawnDef *d) : PathPickup(d, SPR_PREFIX_GROW, 0, 0) {
    p70 = 1;
    SetTick((TickFn)&Grow::Tick);
}
struct Icon1970 : PathPickup {
    Icon1970(SpawnDef *d);
    void Tick() asm("Collectible1970IconTickCallback");
};
Icon1970::Icon1970(SpawnDef *d) : PathPickup(d, SPR_OBJECT_1970S_LEVEL, 1, 0) {
    SetTick((TickFn)&Icon1970::Tick);
    pF6 = 0;
    ctx->f37 = 0;
}
struct SwirlyQ : PathPickup {
    SwirlyQ(SpawnDef *d);
    void Tick() asm("CollectibleSwirlyQTickCallback");
};
SwirlyQ::SwirlyQ(SpawnDef *d) : PathPickup(d, SPR_OBJECT_CURLY_BONUS_EXIT, 1, 0) {
    SetTick((TickFn)&SwirlyQ::Tick);
    pF6 = 0;
    ctx->f37 = 0;
}
extern "C" void CollectibleSwirlyQTickCallback(PathPickup *e) {
    DecorEntityTickWithOffscreenCheck(e);
    if (e->taken || CheckEntityBoxCollision(e, 2)) {
        e->def->type = 7;
        AddSwirlyQs(g_pPlayerState, 1);
        InitDecorEntityWithScreenOffset(e, 0xD0, 0x1C, 1);
        PlayEntityPositionSound(e, g_pPlayerState->swirlyQs == 3 ? FX_PICKUP_CURLY_03 : FX_PICKUP_CURLY);
    }
}
struct SuperWillie : PathPickup {
    SuperWillie(SpawnDef *d);
    void Tick() asm("CollectibleSuperWillieTickCallback");
};
SuperWillie::SuperWillie(SpawnDef *d) : PathPickup(d, SPR_PREFIX_WILLIE, 1, 0) {
    SetTick((TickFn)&SuperWillie::Tick);
}
extern "C" void CollectibleSuperWillieTickCallback(PathPickup *e) {
    DecorEntityTickWithOffscreenCheck(e);
    if (e->taken || CheckEntityBoxCollision(e, 2)) {
        e->def->type = 7;
        AddSuperWillies(g_pPlayerState, 1);
        InitDecorEntityWithScreenOffset(e, 0x118, 0x88, 1);
        PlayEntityPositionSound(e, FX_PICKUP_SUPER_WILLIE);
    }
}

/* Squeaks now and then; bursts when hit. */
struct Hamster : PathPickup {
    u8 timer;                               /* 120 */
    s32 OnHit(u16 ev, s32 arg, Entity *from) asm("DecorEntityCollisionHandlerExt");
    void Wait() asm("DecorSetRandomTimer");
    void Burst() asm("DecorPlaySoundAndAnimate");
    void Remove() asm("DecorEntityDestroyWithParticles");
};
extern "C" {
void DecorSetRandomTimer(Hamster *e) {
    e->timer = (rand() & 0x7F) + 0x30;
    SetEntitySpriteId(e, SPR_PREFIX_HAMSTER, 1);
    e->SetEvent((EventFn)&Hamster::OnTake);
}
void DecorStartWithRandomTimer(Hamster *e) {
    SetEntitySpriteId(e, SPR_OBJECT_HAMSTER_BLINK, 1);
    e->SetEvent((EventFn)&Hamster::OnTakeOrEnd);
    e->SetQueued((TickFn)&Hamster::Wait);
}
void DecorEntityTickWithCollision(Hamster *e) {
    CollisionCheckWrapper(e, 2, 0x1000, 2);
    DecorEntityTickWithOffscreenCheck(e);
    if (e->taken) EntitySetState(e, (TickFn)&Hamster::Burst);
}
void DecorPlaySoundAndAnimate(Hamster *e) {
    PlayEntityPositionSound(e, FX_PICKUP_PRESENT_BALL);
    e->SetTick((TickFn)&Hamster::DriftTick);
    e->SetEvent((EventFn)&Hamster::OnHit);
    SetEntitySpriteId(e, SPR_OBJECT_BALL_COLLECT_BURST, 1);
    e->SetQueued((TickFn)&Hamster::Remove);
}
}

/* Kinds that add nothing to PathPickup's destructor. */
struct Kind01 : PathPickup { ~Kind01(); };
Kind01::~Kind01() { }
struct Kind02 : PathPickup { ~Kind02(); };
Kind02::~Kind02() { }
struct Kind03 : PathPickup { ~Kind03(); };
Kind03::~Kind03() { }
struct Kind04 : PathPickup { ~Kind04(); };
Kind04::~Kind04() { }
struct Kind05 : PathPickup { ~Kind05(); };
Kind05::~Kind05() { }
struct Kind06 : PathPickup { ~Kind06(); };
Kind06::~Kind06() { }
struct Kind07 : PathPickup { ~Kind07(); };
Kind07::~Kind07() { }
struct Kind08 : PathPickup { ~Kind08(); };
Kind08::~Kind08() { }
struct Kind09 : PathPickup { ~Kind09(); };
Kind09::~Kind09() { }
struct Kind10 : PathPickup { ~Kind10(); };
Kind10::~Kind10() { }
struct Kind11 : PathPickup { ~Kind11(); };
Kind11::~Kind11() { }
struct Kind12 : PathPickup { ~Kind12(); };
Kind12::~Kind12() { }
struct Kind13 : PathPickup { ~Kind13(); };
Kind13::~Kind13() { }
struct Kind14 : PathPickup { ~Kind14(); };
Kind14::~Kind14() { }
struct Kind15 : PathPickup { ~Kind15(); };
Kind15::~Kind15() { }
struct Kind16 : PathPickup { ~Kind16(); };
Kind16::~Kind16() { }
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
