/*
 * Objects: vents, teleporters, birds, text boxes, the sign over a platform and
 * the hidden things that make sounds or enemies.
 *
 * @symbol __6EntityUisssUc              InitEntitySprite
 * @symbol __6EntityPUisss               InitEntityWithSprite
 * @symbol __10EntityBases               InitMenuEntityWithVtable
 * @symbol __8ParticleUiG5PointUciii     InitParticleEntity
 * @symbol __7CritterP8SpawnDefPUi       CreateCollectibleFromSpawn
 * @symbol __10FlyingBirdP8SpawnDef      InitFlyingBird
 * @symbol _vt.10FlyingBird              D_800111E8
 * @symbol __9SmallBirdP8SpawnDef        InitFloatingPlatformEntity
 * @symbol _vt.9SmallBird                D_80011208
 * @symbol __10BounceClayP8SpawnDef      InitBounceableClayEntity
 * @symbol _vt.10BounceClay              D_80011128
 * @symbol __7TextBoxP8SpawnDef          InitTextBoxEntity
 * @symbol _vt.7TextBox                  D_800111A8
 * @symbol __4SignUis                    InitSwitchBlockEntity
 * @symbol _vt.4Sign                     D_800110E8
 * @symbol __4DecoP8SpawnDef             InitIndexedSpriteEntity
 * @symbol _vt.4Deco                     D_80011068
 * @symbol __11BirdSpawnerP8SpawnDef     InitEnemySpawnerEntity
 * @symbol _vt.11BirdSpawner             D_800110C8
 * @symbol __9SoundSpotP8SpawnDef        InitCameraTrackingEntity
 * @symbol _vt.9SoundSpot                D_80011048
 * @symbol __10CannonShotiUc            InitDirectionalScaledEntity
 * @const FlyingBirdState_Fly D_800A5B48
 * @const FlyingBirdState_Turn D_800A5B50
 * @const StartAnimSequence13Frames D_800A5B38
 * @const StartAnimSequence7Frames D_800A5B40
 * @const BounceClay_IdleState D_800A5B00
 * @const TeleporterExitState D_800A5B28
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
struct CannonShot : Entity { u8 p100[8]; CannonShot(s32 a, u8 b); };
extern "C" {
extern u32 D_8009B854[], D_8009B844[], D_8009B6BC[], D_8009B430[];
extern s32 D_8009B6E4[];
s16 CalcEntityYFromTileHeight(Entity *e, u8 tile, s16 x, s16 y);
void InterpolateTimedPathPosition(s16 *t, Point *pos, Point *points, s16 count, u8 rate);
void GetEntitySpawnData(GameState *gs, u16 id, void *data, void *count);
void SetAnimationLoopFrame(Entity *e, u32 id);
void SetAnimationSpriteCallback(Entity *e, u32 id);
void SetAnimationActive(Entity *e, u8 on);
u32 GetLevelFlags(void *level);
s32 PlayGameSoundById(u16 id, s32 x);
}
struct Critter : Entity {
    SpawnDef *spawn; u8 p104[0xC];          /* 100 */
    void StandOnFloor() {
        u8 tile = EntityApplyMovementCallbacks(this, x, y + 2);
        if (tile && tile < 0x3C) y = CalcEntityYFromTileHeight(this, tile, x, y + 2);
    }
    Critter(SpawnDef *s, u32 *images);
    ~Critter();
};
struct FlyingBird : Critter {
    Point home; Point *points; s32 voice; s16 count, along; /* 110, 114, 118, 11C, 11E */
    void Tick() asm("FinnModeCollectibleTickCallback");
    void Follow() asm("EnemyPathFollowWithFacingFlip");
    void Fly() asm("FlyingBirdState_Fly");
    void Turn() asm("FlyingBirdState_Turn");
    FlyingBird(SpawnDef *s);
    ~FlyingBird();
};
FlyingBird::FlyingBird(SpawnDef *s) : Critter(s, D_8009B854) {
    SetTick((TickFn)&FlyingBird::Tick);
    home.x = x;
    home.y = y;
    u16 path = spawn->group;
    if (path) {
        SetRender((TickFn)&FlyingBird::Follow);
        GetEntitySpawnData(g_pGameState, path, &points, &count);
        if (count) {
            Point at;
            along = g_pGameState->frame % (count * 8);
            InterpolateTimedPathPosition(&along, &at, points, count, 8);
            x = home.x + at.x;
            y = home.y + at.y;
        } else path = 0;
    }
    if (!path) {
        points = 0;
        x = home.x;
        y = home.y;
    }
    mask = 0;
    p70 = 0;
    voice = PlayEntityPositionSound(this, FX_BIRD_FLY_01);
    EntitySetState(this, (TickFn)&FlyingBird::Fly);
}
void FlyingBird::Follow() {
    s16 was = x;
    Point at;
    along++;
    InterpolateTimedPathPosition(&along, &at, points, count, 8);
    x = home.x + at.x;
    y = home.y + at.y;
    if (x < was ? flipX : (x > was && !flipX)) EntitySetState(this, (TickFn)&FlyingBird::Turn);
}
struct SmallBird : Critter {
    void Tick() asm("CollectibleScaledTickCallback");
    s32 OnIdle(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerIdle");
    void Idle() asm("SmallBirdState_Idle");
    void Turn() asm("SmallBirdState_Turn");
    void One() asm("StartAnimSequence13Frames");
    void Two() asm("StartAnimSequence7Frames");
    SmallBird(SpawnDef *s);
    ~SmallBird();
};
SmallBird::SmallBird(SpawnDef *s) : Critter(s, D_8009B844) {
    if (spawn->type == 0x34) EntitySetState(this, (TickFn)&SmallBird::One);
    else EntitySetState(this, (TickFn)&SmallBird::Two);
    mask = 0;
    p70 = 0;
    StandOnFloor();
}
void SmallBird::Turn() {
    SetEntityFacingDirection(this, 2);
    SetRender(0);
    SetTick((TickFn)&SmallBird::Tick);
    SetEvent((EventFn)&SmallBird::OnIdle);
    SetEntitySpriteId(this, SPR_SMALL_BIRD_RUN_TURN_01, 1);
    SetQueued((TickFn)&SmallBird::Idle);
}

struct BounceClay : Entity {
    SpawnDef *spawn; Point home; Point *points; s16 count, along, p110; /* 100, 104, 108, 10C .. 110 */
    void Follow() asm("EntityPathMovementUpdate");
    void Start() asm("BounceClay_IdleState");
    void Tick() asm("EntityTick_CollisionWithCleanup");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("HazardEventHandler_0x1001_V2");
    void Bounce() asm("HazardActiveState");
    void Idle() asm("BounceClay_IdleState");
    BounceClay(SpawnDef *s);
    ~BounceClay();
};
BounceClay::BounceClay(SpawnDef *s) : Entity(D_8009B6BC, 0x3CA, s->x, s->y) {
    allocSize = 900;
    spawn = s;
    SetupEntityScaleCallbacks(this);
    p110 = 0;
    home.x = x;
    home.y = y;
    u16 path = spawn->group;
    if (path) {
        SetRender((TickFn)&BounceClay::Follow);
        GetEntitySpawnData(g_pGameState, path, &points, &count);
        if (count) {
            Point at;
            along = g_pGameState->frame % (count * 8);
            InterpolateTimedPathPosition(&along, &at, points, count, 8);
            x = home.x + at.x;
            y = home.y + at.y;
        } else path = 0;
    }
    if (!path) {
        points = 0;
        x = home.x;
        y = home.y;
    }
    EntitySetState(this, (TickFn)&BounceClay::Start);
    mask = 0;
    p70 = 0;
}
void BounceClay::Bounce() {
    SetTick((TickFn)&BounceClay::Tick);
    SetEvent((EventFn)&BounceClay::OnEvent);
    SetEntitySpriteId(this, SPR_OBJECT_BUBBLE_BOUNCE_REGENERATE, 1);
    ctx->visible = 1;
    SetQueued((TickFn)&BounceClay::Idle);
}

/* Comes out of the ground a number of times, depending on its kind. */
struct Vent : Entity {
    u32 *images; u8 loops, odd, p106[2]; SpawnDef *spawn; Point off; /* 100, 104, 108, 10C */
    void Show() asm("EntityShowAndActivate");
    void ShowTick() asm("EntityUpdateWithSpawnDataCheck");
    s32 OnShow(u16 ev, s32 arg, Entity *from) asm("EntitySimpleEventPassthrough_V2");
    void Blow() asm("InitEntityWithTypeBasedTimer");
    void BlowTick() asm("EntityUpdateWithCollisionSpawnCheck");
    s32 OnBlow(u16 ev, s32 arg, Entity *from) asm("EntityEventTimerCountdownWithGameState");
    void Hide() asm("InitPlatformEntityState");
};
void Vent::Blow() {
    x -= off.x;
    y -= off.y;
    if (spawn->type == 0x22 || spawn->type == 0x23 || spawn->type == 0x24) g_pGameState->shake = 29;
    if (spawn->type == 0x21) {
        odd = (odd + 1) & 1;
        if (!odd) loops = 2;
        else loops = 4;
    } else if (spawn->type == 0x24) {
        odd = (odd + 1) & 1;
        if (!odd) loops = 2;
        else loops = 3;
    } else if (spawn->type == 0x20 || spawn->type == 0x23) loops = 3;
    else loops = 1;
    ctx->visible = 1;
    SetTick((TickFn)&Vent::BlowTick);
    SetEvent((EventFn)&Vent::OnBlow);
    SetEntitySpriteId(this, images[1], 1);
    SetAnimationLoopFrame(this, 0x01084280);
    SetAnimationSpriteCallback(this, 0x02421405);
    SetAnimationFrameIndex(this, 0);
    SetQueued((TickFn)&Vent::Hide);
}
void Vent::Show() {
    x += off.x;
    y += off.y;
    ctx->visible = 1;
    SetTick((TickFn)&Vent::ShowTick);
    SetEvent((EventFn)&Vent::OnShow);
    SetEntitySpriteId(this, images[0], 1);
    SetQueued((TickFn)&Vent::Blow);
}
struct SwitchVent : Entity {
    SpawnDef *spawn; u8 loops;              /* 100, 104 */
    void Blow() asm("InitSwitchActivatedState");
    void Tick() asm("TimedEntityTickCallbackWithCollision");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("SwitchEventHandler_SetGameFlag");
    void Move() asm("InitSwitchMovingState");
};
void SwitchVent::Blow() {
    loops = 30;
    g_pGameState->shake = 29;
    ctx->visible = 1;
    SetTick((TickFn)&SwitchVent::Tick);
    SetEvent((EventFn)&SwitchVent::OnEvent);
    SetEntitySpriteId(this, SPR_OBJECT_FIRE_WALL, 1);
    SetAnimationLoopFrame(this, 0x01084280);
    SetAnimationSpriteCallback(this, 0x02421405);
    SetAnimationFrameIndex(this, 0);
    SetQueued((TickFn)&SwitchVent::Move);
}
struct Cannon : Entity {
    u8 busy, done; s32 aim;                 /* 100, 104 */
    void Show() asm("PlatformShowAndActivate");
    void Tick() asm("PlatformCollisionTickCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("PlatformEventHandlerSpawnEffect");
    void Hide() asm("PlatformHideAndDisable");
};
void Cannon::Show() {
    ctx->visible = 1;
    SetTick((TickFn)&Cannon::Tick);
    SetEvent((EventFn)&Cannon::OnEvent);
    SetEntitySpriteId(this, 0xFC209480, 1);
    SetQueued((TickFn)&Cannon::Hide);
}
s32 Cannon::OnEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case EV_ANIM_END:
        if (busy) done = 1;
        EntityProcessCallbackQueue(this);
        break;
    case EV_ANIM_CUE:
        switch ((u32)arg) {
        case 0x070E0185:
        case 0x870E0184: {
            Point at;
            at.x = x;
            at.y = y;
            Particle *p = new Particle(0xFC209480, at, flipX, baseScaleX, 0x3D4, 0);
            AddEntityToSortedRenderList(g_pGameState, p);
            p->ctx->SetBlend(1);
            break;
        }
        case 0x6C1951CD:
            if (!busy) AddEntityToSortedRenderList(g_pGameState, new CannonShot(aim, 1));
            break;
        }
        break;
    }
    return 0;
}

struct TextBox : Entity {
    SpawnDef *spawn; Entity *back; u8 phase, shown, p10A; /* 100, 104, 108 */
    void Tick() asm("TextBoxTickCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("StubReturnZero");
    TextBox(SpawnDef *s);
    ~TextBox();
};
TextBox::TextBox(SpawnDef *s) : Entity(SPR_OBJECT_TEXT_BOX_MESSAGES, 0x3DE, s->x - 30, s->y + 2, 0) {
    allocSize = 900;
    spawn = s;
    SetTick((TickFn)&TextBox::Tick);
    SetEvent((EventFn)&TextBox::OnEvent);
    phase = g_pGameState->frame & 3;
    if ((u32)spawn->group < 15) SetAnimationFrameIndex(this, spawn->group);
    SetAnimationActive(this, 0);
    back = new Entity(SPR_OBJECT_TEXT_BOX, 0x3DD, spawn->x - 30, spawn->y + 2, 0);
    AddEntityToSortedRenderList(g_pGameState, back);
    shown = 0;
    p10A = 0;
}

struct Sign : Entity {
    Entity *owner; s32 p104; Point p108, off; u8 gone, look; /* 100 .. 111 */
    void Tick() asm("TrackerEntityTickCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandler_SetFlag0x110");
    Sign(u32 sprite, s16 z);
    ~Sign();
};
Sign::Sign(u32 sprite, s16 z) : Entity(sprite, z, 160, 120, 0) {
    allocSize = 901;
    gone = 0;
    owner = 0;
    p104 = 0;
    p108.x = 0;
    p108.y = 0;
    off.x = 0;
    off.y = 0;
    if (g_pGameState->worldScale == 0xC000 && !((GetLevelFlags(g_pGameState->level) >> 11) & 1)) SetupEntityScaleCallbacks(this);
    SetTick((TickFn)&Sign::Tick);
    SetEvent((EventFn)&Sign::OnEvent);
    look = 1;
    drawAlways = 1;
    ctx->SetBlend(1);
}
s32 Sign::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_GONE) gone = 1;
    return 0;
}
struct Deco : Entity {
    SpawnDef *spawn;                        /* 100 */
    void Tick() asm("EntityOffscreenParentCleanupTick");
    Deco(SpawnDef *s);
    ~Deco();
};
Deco::Deco(SpawnDef *s) : Entity(D_8009B430[s->group], 0x3C5, s->x, s->y - 1, 0) {
    ctx->SetBlend(1);
    spawn = s;
    SetTick((TickFn)&Deco::Tick);
}

struct Teleporter : Entity {
    u8 left, p101[3]; s32 size; Entity *glow; /* 100, 104, 108 */
    void Tick() asm("TeleporterTransitionTickCallback");
    void Rest() asm("TeleporterExitState");
};
void Teleporter::Tick() {
    if (left) {
        left--;
        if (left < 32) SetSize((D_8009B6E4[left & 7] * size) >> 8);
        else if (left >= 60) SetSize(size - (left - 60) * (size / 30));
    } else EntitySetState(this, (TickFn)&Teleporter::Rest);
    if (glow) glow->SetSize(baseScaleX);
    EntityUpdateCallback(this);
}
struct Gate : Entity {
    SpawnDef *spawn; Entity *sign; u8 p108[4], left; /* 100, 104, 10C */
    void Open() asm("InitTeleporterActivatingState");
    void Tick() asm("TeleporterActivateTickCallback");
};
void Gate::Open() {
    left = 108;
    SetEntitySpriteId(this, SPR_OBJECT_LEVEL_EXIT_BALL_IDLE, 1);
    SetTick((TickFn)&Gate::Tick);
    if (sign) {
        if (spawn->type == 0x68) SetEntitySpriteId(sign, SPR_OBJECT_CURLY_BONUS_EXIT, 1);
        else if (spawn->type == 0x69) SetEntitySpriteId(sign, SPR_OBJECT_LEVEL_EXIT_1970_TACK_ON_1, 1);
    }
}

struct BirdSpawner : EntityBase {
    Point at; s16 wait, p22; SpawnDef *spawn; s32 scaleX, scaleY; /* 1C .. 2C */
    void Tick() asm("SpawnerEntityTickCallback");
    BirdSpawner(SpawnDef *s);
    ~BirdSpawner();
};
BirdSpawner::BirdSpawner(SpawnDef *s) : EntityBase(100) {
    scaleX = 0x8000;
    scaleY = 0x8000;
    spawn = s;
    at.x = s->x;
    at.y = s->y;
    SetTick((TickFn)&BirdSpawner::Tick);
    wait = (rand() & 0x7F) + 8;
}
struct SoundSpot : EntityBase {
    SpawnDef *spawn; s32 voice; s16 x;      /* 1C, 20, 24 */
    void Tick() asm("SoundEmitterWithPanningTick");
    s32 X() { return x; }
    s16 Away() { return x - g_pGameState->camX; }
    s32 Away2() { return x - g_pGameState->camX; }
    SoundSpot(SpawnDef *s);
    ~SoundSpot();
};
SoundSpot::SoundSpot(SpawnDef *s) : EntityBase(1100) {
    spawn = s;
    x = s->x;
    voice = PlayGameSoundById(spawn->group, x - g_pGameState->camX);
    SetTick((TickFn)&SoundSpot::Tick);
}
