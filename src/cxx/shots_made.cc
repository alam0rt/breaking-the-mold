/*
 * Things that are thrown and fired, and the balls Joe-Head-Joe throws.
 *
 * @symbol __6EntityUisssUc InitEntitySprite
 * @symbol __6EntityPUisss InitEntityWithSprite
 * @symbol _._6Entity DestroyEntityAndFreeMemory
 * @symbol __3FoePUiss CreateCollectibleAtPosition
 * @symbol __10DeathTrailP6Entity InitPlayerDeathParticle
 * @symbol __6BadDogssUcUci InitBadDog
 * @symbol _vt.6BadDog D_80011528
 * @symbol __9FirstShotssUci InitEntity_ScaledSprite1
 * @symbol _vt.9FirstShot D_80011588
 * @symbol __8SpinShotssUci InitEntity_ScaledAnimated1
 * @symbol _vt.8SpinShot D_80011548
 * @symbol __9AimedShotssiii InitHomingProjectileEntity
 * @symbol _vt.9AimedShot D_80011508
 * @symbol __8SoftBallssUc InitEntity_ScaledSprite2
 * @symbol _vt.8SoftBall D_800113C8
 * @symbol __9SpikyBallssUcUc InitJoeHeadJoeBallSpiky
 * @symbol _vt.9SpikyBall D_80011448
 * @symbol __9SlideShotssUc InitDirectionalPositionEntity
 * @symbol _vt.9SlideShot D_80011488
 * @symbol __10WillieShotssUc InitSuperWillieProjectile
 * @symbol _vt.10WillieShot D_800114A8
 * @symbol __9RoundBallssUc InitJoeHeadJoeBallRegular
 * @symbol _vt.9RoundBall D_80011468
 * @symbol __9SplitBallUissUc InitConditionalStateEntity
 * @symbol _vt.9SplitBall D_80011408
 * @symbol __11SpecialBallssUc InitJoeHeadJoeBallSpecial
 * @symbol _vt.11SpecialBall D_80011428
 * @symbol __8FallShotsss InitSimpleParameterEntity
 * @symbol _vt.8FallShot D_800114C8
 * @symbol __11FallingDropss InitNegativeVelocityEntity
 * @symbol _vt.11FallingDrop D_800113E8
 * @const BadDogState_Shot3 D_800A5C90
 * @const BadDogState_Shot1 D_800A5C98
 * @const BadDogState_Shot2 D_800A5CA0
 * @const JoeHeadJoeBallRegularInitState D_800A5CB0
 * @const JoeHeadJoeState_HideAndNotifyGameState D_800A5CB8
 * @const JoeHeadJoeState_EnterCollisionState D_800A5CC0
 * @const JoeHeadJoeBallStopSound D_800A5CC8
 * @const JoeHeadJoeState_CollisionTick D_800A5CD0
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
extern "C" {
extern u32 D_8009BBC8[], D_8009BBEC[], D_8009C0E8[], D_8009C0DC[];
extern Point D_8009BC08[];
void AddToUpdateQueue(GameState *gs, Entity *e);
u8 RemoveCheckpointEntityById(GameState *gs, Entity *e);
void SendMessageToPlayer(GameState *gs, s32 mask, s32 ev, s32 arg, Entity *from);
void SetAnimationLoopFrame(Entity *e, u32 cue);
void SetAnimationSpriteCallback(Entity *e, u32 cue);
}
/* Room for a few more sprites. */
struct Heap {
    u8 p0[0xA29E], freeSlots, pA29F[0xA64C - 0xA29F]; u16 freeBlocks;
    u8 HasRoom() { return freeBlocks >= 0xA00 && freeSlots >= 0x10; }
};
#define HEAP ((Heap *)g_pBlbHeapBase)
struct Projectile : Entity {
    Projectile(u32 *sprites, s16 z, s16 px, s16 py) : Entity(sprites, z, px, py) { }
    Projectile(u32 image, s16 z, s16 px, s16 py) : Entity(image, z, px, py, 0) { }
    void Remove() { g_pGameState->Send(EV_GAME, 0, this); }
    void MovePath() asm("ApplyAnimationPositionOffsets");
    ~Projectile();
};
static inline void Resize(Entity *e, s32 s) {
    if (s != 0x10000) {
        e->SetSize(s);
        e->scaleX = s;
        e->scaleY = s;
        e->SetXform((CoordFn)&Placed::ScaleX);
        e->SetYform((CoordFn)&Placed::ScaleY);
    }
}
struct Foe : Entity { u8 p100[0x10]; Foe(u32 *sprites, s16 px, s16 py); ~Foe(); };
struct BadDog : Foe {
    u8 angle, p111; s16 speed; u8 p114, p115; /* 110 .. 115 */
    void Tick() asm("EntityTick_WithParticleSpawn");
    void First() asm("BadDogState_Shot3");
    void Second() asm("BadDogState_Shot1");
    void Third() asm("BadDogState_Shot2");
    BadDog(s16 px, s16 py, u8 left, u8 kind, s32 scale);
    ~BadDog();
};
BadDog::BadDog(s16 px, s16 py, u8 left, u8 kind, s32 scale) : Foe(D_8009BBC8, px, py) {
    allocSize = 0x38E;
    AddToUpdateQueue(g_pGameState, this);
    SetTick((TickFn)&BadDog::Tick);
    SetEntityFacingDirection(this, !left);
    Resize(this, scale);
    speed = 1;
    angle = !left ? 0x20 : 0x60;
    p114 = 20;
    p115 = 0;
    if (kind == 0) EntitySetState(this, (TickFn)&BadDog::First);
    else if (kind == 1) EntitySetState(this, (TickFn)&BadDog::Second);
    else EntitySetState(this, (TickFn)&BadDog::Third);
}
struct FirstShot : Projectile {
    void Move() asm("MoveEntityForward5px");
    void Tick() asm("EnemyTickWithCollisionAndOffscreen");
    FirstShot(s16 px, s16 py, u8 left, s32 scale);
    ~FirstShot();
};
FirstShot::FirstShot(s16 px, s16 py, u8 left, s32 scale) : Projectile(0x518B11B2, 0x3C8, px, py) {
    SetRender((TickFn)&FirstShot::Move);
    SetTick((TickFn)&FirstShot::Tick);
    SetEntityFacingDirection(this, left);
    Resize(this, scale);
}
void FirstShot::Tick() {
    EntityUpdateCallback(this);
    if (IsEntityOffScreen(this)) Remove();
    if (CollisionCheckWrapper(this, 2, EV_HURT, 1)) Remove();
}
struct SpinShot : Projectile {
    void Move() asm("ProjectileMoveHorizontal");
    void Tick() asm("ProjectileEntityTick");
    SpinShot(s16 px, s16 py, u8 left, s32 scale);
    ~SpinShot();
};
SpinShot::SpinShot(s16 px, s16 py, u8 left, s32 scale) : Projectile(SPR_PROJECTILE_SNOWBALL_01, 0x3CB, px, py) {
    SetRender((TickFn)&SpinShot::Move);
    SetTick((TickFn)&SpinShot::Tick);
    SetEntityFacingDirection(this, left);
    Resize(this, scale);
    SetAnimationLoopFrame(this, 0x01084280);
    SetAnimationSpriteCallback(this, 0x02421405);
    SetAnimationFrameIndex(this, 0);
}
struct AimedShot : Projectile {
    s32 vx, vy;                             /* 100, 104 */
    void Move() asm("ProjectileApplyVelocity");
    void Tick() asm("EntityTickWithAutoDestroy");
    AimedShot(s16 px, s16 py, s32 speedX, s32 speedY, s32 turn);
    ~AimedShot();
};
AimedShot::AimedShot(s16 px, s16 py, s32 speedX, s32 speedY, s32 turn) : Projectile(SPR_PROJECTILE_NORMAL_BALL, 0x3DE, px, py) {
    allocSize = 100;
    vx = speedX;
    vy = speedY;
    SetRender((TickFn)&AimedShot::Move);
    SetTick((TickFn)&AimedShot::Tick);
    rotation = turn - 0x400;
    if (tick) (this->*tick)();
}
void AimedShot::Tick() {
    EntityUpdateCallback(this);
    if (IsEntityOffScreen(this)) Remove();
    if (CollisionCheckWrapper(this, 4, EV_SHOT, 0)) Remove();
}
struct PlainShot : Projectile { void Tick() asm("ProjectileUpdateWithCleanup"); };
void PlainShot::Tick() {
    EntityUpdateCallback(this);
    u8 tile = EntityApplyMovementCallbacks(this, x, y);
    if (IsEntityOffScreen(this) || tile == 0x65) Remove();
    if (CollisionCheckWrapper(this, 4, EV_SHOT, 0)) Remove();
}
struct SoftBall : Projectile {
    s32 vy, vx; u8 left, p109; u16 life;    /* 100 .. 10A */
    void Move() asm("JoeHeadJoeApplyPhysicsWithBounce");
    void Tick() asm("JoeHeadJoeTickWithTimer");
    SoftBall(s16 px, s16 py, u8 toLeft);
    ~SoftBall();
};
SoftBall::SoftBall(s16 px, s16 py, u8 toLeft) : Projectile(SPR_PROJECTILE_ROBOT, 0x3C8, px, py) {
    SetupEntityScaleCallbacks(this);
    x = px;
    y = py;
    left = toLeft;
    vx = 0;
    ctx->SetBlend(1);
    allocSize = 0x38E;
    vy = 0;
    SetRender((TickFn)&SoftBall::Move);
    SetTick((TickFn)&SoftBall::Tick);
    life = 180;
}
struct SpikyBall : Projectile {
    u8 bounces, p101[3]; s32 voice;         /* 100, 104 */
    void Move() asm("JoeHeadJoeUpdatePosition");
    void Tick() asm("JoeHeadJoeTickWithSoundPanning");
    SpikyBall(s16 px, s16 py, u8 left, u8 n);
    ~SpikyBall();
};
SpikyBall::SpikyBall(s16 px, s16 py, u8 left, u8 n) : Projectile(SPR_PROJECTILE_FIRE_SHOT_1, 0x3CA, px, py) {
    voice = PlayEntityPositionSound(this, FX_AMBIENT_TORCH);
    ctx->SetBlend(1);
    bounces = n;
    allocSize = 0x38E;
    SetRender((TickFn)&SpikyBall::Move);
    SetTick((TickFn)&SpikyBall::Tick);
    SetEntityFacingDirection(this, left);
}
void SpikyBall::Tick() {
    UpdateEntitySoundPanning(this, voice);
    EntityUpdateCallback(this);
    if (IsEntityOffScreen(this)) Remove();
    if (CollisionCheckWrapper(this, 2, EV_HURT, 1)) Remove();
}
struct SlideShot : Projectile {
    s16 homeX, homeY, step;                 /* 100 .. 104 */
    void Move() asm("BouncingProjectileTick");
    void Tick() asm("EntityTickCollisionNotify");
    SlideShot(s16 px, s16 py, u8 left);
    ~SlideShot();
};
SlideShot::SlideShot(s16 px, s16 py, u8 left) : Projectile(SPR_BOSS_MEGA_PROJECTILE, 0x3CA, px, py) {
    allocSize = 0x38E;
    SetTick((TickFn)&SlideShot::Tick);
    SetRender((TickFn)&SlideShot::Move);
    SetEntityFacingDirection(this, !left);
    SetEntitySpriteId(this, SPR_BOSS_MEGA_PROJECTILE, 1);
    homeX = x;
    homeY = y;
    step = 0;
}
struct DeathTrail : EntityBase { u8 p1C[0x6C]; DeathTrail(Entity *of); };
/* Super Willie: flies a fixed path, growing, and frees those he passes. */
struct WillieShot : Projectile {
    s16 homeX, homeY; u8 step, p105; u16 wait; /* 100 .. 106 */
    void Move() asm("DeathAnimationTick");
    void Tick() asm("PlayerDeathGrowingTick");
    void WaitTick() asm("DelayedDeathTimerTick");
    void SetHitbox(s16 l, s16 t, s16 r, s16 b) { bx0 = l; by0 = t; bx1 = r; by1 = b; }
    WillieShot(s16 px, s16 py, u8 left);
    ~WillieShot();
};
WillieShot::WillieShot(s16 px, s16 py, u8 left) : Projectile(SPR_PROJECTILE_SUPER_WILLIE, 9000, px, py) {
    SetEntityFacingDirection(this, left);
    SetRender((TickFn)&WillieShot::Move);
    SetTick((TickFn)&WillieShot::Tick);
    wait = 0;
    step = 0;
    pF6 = 0;
    homeX = x;
    homeY = y;
    ctx->seeThrough = 0;
}
void WillieShot::Move() {
    if (flipX) x = homeX - D_8009BC08[step].x;
    else x = homeX + D_8009BC08[step].x;
    y = homeY + D_8009BC08[step].y;
    if (++step >= 200) {
        SetRender(0);
        SetTick((TickFn)&WillieShot::WaitTick);
        wait = 40;
        ctx->visible = 0;
    }
}
void WillieShot::Tick() {
    SetSize(baseScaleX + 0x270);
    EntityUpdateCallback(this);
    bx0 = (box.l * baseScaleX) >> 16;
    by0 = (box.t * baseScaleY) >> 16;
    bx1 = (box.r * baseScaleX) >> 16;
    by1 = (box.b * baseScaleY) >> 16;
    Entity *hit = (Entity *)CollisionCheckWrapper(this, 0x20, EV_TAKE, 0);
    if (hit && RemoveCheckpointEntityById(g_pGameState, hit)) AddToZOrderList(g_pGameState, hit);
    if (!(g_pGameState->frame & 3) && spriteId && HEAP->HasRoom()) AddEntityToSortedRenderList(g_pGameState, (Entity *)new DeathTrail(this));
}
void WillieShot::WaitTick() {
    EntityUpdateCallback(this);
    if (--wait == 0) {
        g_pGameState->subject->Send(EV_GONE, 0, this);
        Remove();
    }
}
struct RoundBall : Projectile {
    s32 voice;                              /* 100 */
    void Tick() asm("EntityCollisionStateChange");
    void RollTick() asm("FallingSoundEntityTick");
    s32 OnNothing(u16 ev, s32 arg, Entity *from) asm("StubReturnZero");
    void Start() asm("JoeHeadJoeBallRegularInitState");
    void Roll() asm("JoeHeadJoeBallStartRolling");
    void Burst() asm("JoeHeadJoeState_EnterCollisionState");
    void Hide() asm("JoeHeadJoeState_HideAndNotifyGameState");
    void StopSound() asm("JoeHeadJoeBallStopSound");
    RoundBall(s16 px, s16 py, u8 left);
    ~RoundBall();
};
RoundBall::RoundBall(s16 px, s16 py, u8 left) : Projectile(D_8009BBEC, 0x3CA, px, py) {
    allocSize = 0x38E;
    SetTick((TickFn)&RoundBall::Tick);
    SetRender((TickFn)&Projectile::MovePath);
    SetEntityFacingDirection(this, left);
    EntitySetState(this, (TickFn)&RoundBall::Start);
    voice = -1;
}
void RoundBall::Roll() {
    voice = PlayEntityPositionSound(this, FX_BOSS_HEAD_EYE_ROLL);
    SetEntitySpriteId(this, SPR_BOSS_JOEHEAD_EYE_ROLL, 1);
    SetEvent((EventFn)&RoundBall::OnNothing);
    SetTick((TickFn)&RoundBall::RollTick);
    SetQueued((TickFn)&RoundBall::Burst);
    EntitySetCallback(this, (TickFn)&RoundBall::StopSound);
}
void RoundBall::RollTick() {
    UpdateEntitySoundPanning(this, voice);
    if (EntityApplyMovementCallbacks(this, x, y + 8) != 0x65) EntitySetState(this, (TickFn)&RoundBall::Burst);
    EntityUpdateCallback(this);
    if (CollisionCheckWrapper(this, 2, EV_HURT, 1)) EntitySetState(this, (TickFn)&RoundBall::Hide);
}
struct SplitBall : Projectile {
    s32 vy; u8 damage;                      /* 100, 104 */
    void Move() asm("JoeHeadJoeApplyGravity");
    void Tick() asm("JoeHeadJoeTickWithOffscreenCheck");
    SplitBall(u32 image, s16 px, s16 py, u8 small);
    ~SplitBall();
};
SplitBall::SplitBall(u32 image, s16 px, s16 py, u8 small) : Projectile(image, 0x3CC, px, py) {
    damage = 2;
    if (small) damage = 1;
    allocSize = 0x38E;
    vy = 0;
    SetRender((TickFn)&SplitBall::Move);
    SetTick((TickFn)&SplitBall::Tick);
}
void SplitBall::Tick() {
    EntityUpdateCallback(this);
    if (IsEntityOffScreen(this)) Remove();
    if (CollisionCheckWrapper(this, 2, EV_HURT, damage)) Remove();
}
struct SpecialBall : Projectile {
    void Start() asm("JoeHeadJoeState_CollisionTick");
    SpecialBall(s16 px, s16 py, u8 left);
    ~SpecialBall();
};
SpecialBall::SpecialBall(s16 px, s16 py, u8 left) : Projectile(D_8009C0E8, 0x3CA, px, py) {
    allocSize = 0x38E;
    flipX = left;
    AddToUpdateQueue(g_pGameState, this);
    SetupEntityScaleCallbacks(this);
    SetRender((TickFn)&Projectile::MovePath);
    EntitySetState(this, (TickFn)&SpecialBall::Start);
    mask = 0;
    p70 = 0;
}
struct FallShot : Projectile {
    s32 vy; s16 vx;                         /* 100, 104 */
    void Move() asm("JoeHeadJoeBallFallCallback");
    void Tick() asm("ProjectileTickWithCollision");
    FallShot(s16 px, s16 py, s16 speed);
    ~FallShot();
};
FallShot::FallShot(s16 px, s16 py, s16 speed) : Projectile(D_8009C0DC, 0x3C8, px, py) {
    allocSize = 0x38E;
    vx = speed;
    vy = 0;
    SetRender((TickFn)&FallShot::Move);
    SetTick((TickFn)&FallShot::Tick);
}
void FallShot::Move() {
    vy += 0x5000;
    if (vy > 0x80000) vy = 0x80000;
    s32 fy = (y << 16) + yf;
    s32 nx = (u16)x + (u16)vx;
    fy += vy;
    x = nx;
    y = fy >> 16;
    yf = fy;
    u8 tile = EntityApplyMovementCallbacks(this, x, y);
    if (IsSolid(tile)) {
        y = (y & 0xFFF0) - (GetSlopeHeightAtSubpixel(g_pGameState, tile, x) - 15);
        SetRender(0);
        PlayEntityPositionSound(this, FX_SKULL_BOMBER_STICK);
        SetEntitySpriteId(this, SPR_SKULL_DRIVEY_RUN_PROJECTILE_2, 1);
    }
}
void FallShot::Tick() {
    EntityUpdateCallback(this);
    if (IsEntityOffScreen(this)) Remove();
    if (CollisionCheckWrapper(this, 2, EV_HURT, 1)) Remove();
}
struct FallingDrop : Projectile {
    s32 vy;                                 /* 100 */
    void Move() asm("JoeHeadJoeApplyGravitySlow");
    void Tick() asm("JoeHeadJoeTickWithPlayerMessage");
    FallingDrop(s16 px, s16 py);
    ~FallingDrop();
};
FallingDrop::FallingDrop(s16 px, s16 py) : Projectile(SPR_BOSS_KLOGG_DROP_GOOD, 0x3CC, px, py) {
    allocSize = 0x44C;
    vy = -0x80000;
    SetRender((TickFn)&FallingDrop::Move);
    SetTick((TickFn)&FallingDrop::Tick);
}
void FallingDrop::Tick() {
    EntityUpdateCallback(this);
    if (IsEntityOffScreen(this)) {
        SendMessageToPlayer(g_pGameState, 4, 0x1019, 0, this);
        Remove();
    }
    if (CollisionCheckWrapper(this, 4, EV_SHOT, 0)) Remove();
}
