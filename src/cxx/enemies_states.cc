/*
 * The enemies' states, ticks and event handlers, and their destructors.
 *
 * @symbol __6EntityUisssUc           InitEntitySprite
 * @symbol __6EntityPUisss            InitEntityWithSprite
 * @symbol _._6Entity                 DestroyEntityAndFreeMemory
 * @symbol __8ParticleUiG5PointUciii  InitParticleEntity
 * @symbol __9TimedShotssUci          InitProjectileWithTimer
 * @symbol _vt.10EntityBase           D_80010E04
 * @symbol _vt.5Enemy                 D_80010DE4
 * @symbol _._5Enemy                  EntityDestroyCallback_Vt80010DE4
 * @symbol __5EnemyP8SpawnDefUi       InitCollectibleEntityFromSpawn
 * @symbol __5EnemyP8SpawnDefPUi      CreateCollectibleFromSpawn
 * @symbol __5EnemyUiss               InitCollectibleEntityDirect
 * @symbol __5EnemyPUiss              CreateCollectibleAtPosition
 * @symbol _vt.5Flyer                 D_80010DA4
 * @symbol _._5Flyer                  DestroySoundEmitterEntity
 * @symbol _vt.10JumpMonkey           D_80010D84
 * @symbol __10JumpMonkeyP8SpawnDef   InitJumpMonkey
 * @symbol _vt.10HoleMonkey           D_80010D64
 * @symbol __10HoleMonkeyP8SpawnDef   InitJumpMonkey2
 * @symbol _vt.10PathHazard           D_80010CE4
 * @symbol _._10PathHazard            DestroySoundEntityWithVoice
 * @symbol _vt.10ThrownBall           D_80010C64
 * @symbol __10ThrownBallss           InitProjectilePathEntity
 * @symbol _._10ThrownBall            EntityDestroyCallback_Vt80010C64
 * @symbol _vt.10HoverRobot           D_80010C44
 * @symbol _._10HoverRobot            DestroyEntityWithSoundAndChild
 * @symbol _._8FreeOnly               EntityDestroyCallback_Vt80010E04
 * @symbol _vt.5Plain                 D_80010E04
 * @symbol _._5Plain                  EntityDestroyCallback_Vt80010E04_80041434
 * @symbol __dl__5PlainPvUi           FreeEntityNoTeardown_80041468
 * @symbol _._5Kind1                  EntityDestroyCallback_Vt80010DE4_800410bc
 * @symbol _._5Kind2                  EntityDestroyCallback_Vt80010DE4_80041120
 * @symbol _._5Kind3                  EntityDestroyCallback_Vt80010DE4_800411cc
 * @symbol _._5Kind4                  EntityDestroyCallback_Vt80010DE4_80041230
 * @symbol _._5Kind5                  EntityDestroyCallback_Vt80010DE4_80041294
 * @symbol _._5Kind6                  EntityDestroyCallback_Vt80010DE4_800412f8
 * @symbol _._5Kind7                  EntityDestroyCallback_Vt80010DE4_8004135c
 * @symbol _._5Kind8                  EntityDestroyCallback_Vt80010DE4_800413c0
 * @const EnemyStartMovingWithSound D_800A5A68
 * @const JumpMonkeyState_Jump D_800A5A78
 * @const JumpMonkeyState_Idle D_800A5A80
 * @const JumpMonkey2State_Idle D_800A5A88
 * @const JumpMonkey2State_JumpB D_800A5A90
 * @const EntitySetFacingRight D_800A5AD0
 */
#include "game.hh"
#include "Game/entity_events.h"
#include "asset_names.hh"

extern "C" {
extern u32 jumpMonkeySprites[] asm("D_8009B4DC"), jumpMonkey2Sprites[] asm("D_8009B4EC");
extern u32 walkSequenceA[] asm("D_8009B55C"), walkSequenceB[] asm("D_8009B57C"), walkSequenceC[] asm("D_8009B59C");
extern u32 shootSequenceA[] asm("D_8009B5BC"), shootSequenceB[] asm("D_8009B5D4"), shootSequenceC[] asm("D_8009B5EC");
s16 CalcEntityYFromTileHeight(Entity *e, u8 tile, s16 x, s16 y);
void ApplyAnimationPositionOffsets(Entity *e);
void SetAnimationLoopFrame(Entity *e, u32 event);
void SetAnimationSpriteCallback(Entity *e, u32 event);
void SetAnimationFrameCallback(Entity *e, u32 event);
void SetAnimationLoopFrameIndex(Entity *e, s16 frame);
void StartAnimationSequence(Entity *e, u32 *states, s16 count);
void RemoveEntityFromAllLists(GameState *gs, Entity *e);
u8 CheckEntityBehindCamera(Entity *e);
void SpawnCollectibleParticles(Entity *e, s32 dx, s32 dy);
void CollectibleTickCallback(Entity *e);
void CollectibleSparkleTickCallback(Entity *e);
void CheckCollectibleOffscreen(Entity *e);
void InitEntityWithDeathSpawn(Entity *e);
}

/* Play the start once, then loop between two marked frames. */
#define LOOP_BETWEEN_MARKS(e, last) \
    SetAnimationLoopFrame(e, 0x01084280); \
    SetAnimationSpriteCallback(e, last); \
    SetAnimationFrameIndex(e, 0)

struct Enemy : Entity {
    SpawnDef *spawn; u16 timer; u8 hit, gone; Entity *holder; u8 p10C, solid, p10E[2]; /* 100, 104 .. 10D */
    void Setup(SpawnDef *s) asm("InitCollectibleEntity");
    void Tick() asm("CollectibleTickCallback");
    void TimerTick() asm("TimedCollectibleTickCallback");
    void SparkleTick() asm("CollectibleSparkleTickCallback");
    void Sway() asm("ApplyAnimationPositionOffsets");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWalk");
    s32 OnEnd(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerIdle");
    /* 0x1002 and 0x1001 are hits; 0x1008 lets a homing shot claim the enemy. */
    s32 Base(u16 ev, Entity *from) {
        s32 result = 0;
        switch (ev) {
        case EVT_TOKEN_QUERY:
            hit = 1;
            if (from == holder) holder = 0;
            result = (s32)this;
            break;
        case EVT_SET_READY:
            hit = 1;
            break;
        case EVT_TOKEN_CLAIM:
            if (!holder) {
                holder = from;
                result = 1;
            }
            break;
        }
        return result;
    }
    void StandOnFloor() {
        u8 tile = EntityApplyMovementCallbacks(this, x, y + 2);
        if (tile && tile < 0x3C) y = CalcEntityYFromTileHeight(this, tile, x, y + 2);
    }
    Enemy(SpawnDef *s, u32 image);
    Enemy(SpawnDef *s, u32 *images);
    Enemy(u32 image, s16 px, s16 py);
    Enemy(u32 *images, s16 px, s16 py);
    ~Enemy();
};
Enemy::Enemy(SpawnDef *s, u32 image) : Entity(image, 0x3CA, s->x, s->y - 1, 0) { Setup(s); }
Enemy::Enemy(SpawnDef *s, u32 *images) : Entity(images, 0x3CA, s->x, s->y - 1) { Setup(s); }
Enemy::Enemy(u32 image, s16 px, s16 py) : Entity(image, 0x3CA, px, py, 0) { Setup(0); }
Enemy::Enemy(u32 *images, s16 px, s16 py) : Entity(images, 0x3CA, px, py) { Setup(0); }
Enemy::~Enemy() { }

struct Walker : Enemy {
    u8 steps, waitOneLoop, wait, p113; u32 *images; u8 canLook; /* 110, 114, 118 */
    void IdleTick() asm("WalkerIdleTick");
    void SparkleTimerTick() asm("TimedSparkleCollectibleTick");
    void Follow() asm("EntityGroundSnapWithAnimation");
    s32 OnBlinkEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWithRandomWalk");
    s32 OnLookEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWithDelayedWalk");
    s32 OnTurnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandler0x1001_1002_1008_V2");
    s32 OnRunEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandler0x1001_1002_1008");
};

extern "C" void WalkerState_Idle(Walker *e);
extern "C" void WalkerState_IdleBlink(Walker *e);
extern "C" void WalkerState_IdleBob(Walker *e);
extern "C" void WalkerState_IdleAlt(Walker *e);
extern "C" void WalkerState_Run(Walker *e);

void Enemy::TimerTick() {
    if (timer && --timer == 0) ProcessQueue();
    Tick();
}
s32 Enemy::OnEvent(u16 ev, s32 arg, Entity *from) { return Base(ev, from); }
s32 Enemy::OnEnd(u16 ev, s32 arg, Entity *from) {
    s32 result = Base(ev, from);
    if (ev == EVT_ANIM_END) ProcessQueue();
    return result;
}

extern "C" void TimedSparkleCollectibleTick(Enemy *e) {
    if (e->timer && --e->timer == 0) EntityProcessCallbackQueue(e);
    CollectibleSparkleTickCallback(e);
}
void Walker::IdleTick() {
    if (wait && --wait == 0) {
        if (canLook && (rand() & 1)) WalkerState_IdleAlt(this);
        else if (rand() & 1) WalkerState_IdleBlink(this);
        else WalkerState_IdleBob(this);
    }
    if (timer && --timer == 0) ProcessQueue();
    SparkleTick();
}
extern "C" s32 EntityEventHandler0x1001_1002_1008_V2(Enemy *e, u16 ev, s32 arg, Entity *from) {
    s32 result = e->Base(ev, from);
    if (ev == EVT_ANIM_END) EntityProcessCallbackQueue(e);
    return result;
}
s32 Walker::OnBlinkEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = Base(ev, from);
    if (ev == EVT_ANIM_END) {
        wait = (rand() & 0xF) + 8;
        WalkerState_Idle(this);
    }
    return result;
}
/* Moves with the animation and keeps the feet on sloping ground. */
void Walker::Follow() {
    if (frame == 0) {
        if (waitOneLoop) {
            Sway();
            waitOneLoop = 0;
        }
    } else Sway();
    u8 tile = EntityApplyMovementCallbacks(this, x, y - 7);
    if (tile && tile < 0x3C) y = CalcEntityYFromTileHeight(this, tile, x, y - 7);
    else {
        tile = EntityApplyMovementCallbacks(this, x, y + 2);
        if (tile && tile < 0x3C) y = CalcEntityYFromTileHeight(this, tile, x, y + 2);
    }
}
extern "C" void EntityStartWalkWithTimer0x2d(Walker *e) {
    e->wait = (rand() & 0xF) + 4;
    e->timer = 45;
    WalkerState_Idle(e);
}
extern "C" void EntityStartWalkWithTimer10(Walker *e) {
    e->wait = (rand() & 0xF) + 4;
    e->timer = 10;
    WalkerState_Idle(e);
}
extern "C" void WalkerState_Idle(Walker *e) {
    e->SetRender(0);
    e->SetTick((TickFn)&Walker::IdleTick);
    e->SetEvent((EventFn)&Walker::OnEvent);
    SetEntitySpriteId(e, e->images[1], 1);
}
extern "C" void WalkerState_IdleBlink(Walker *e) {
    e->SetRender(0);
    e->SetTick((TickFn)&Walker::SparkleTimerTick);
    e->SetEvent((EventFn)&Walker::OnBlinkEvent);
    SetEntitySpriteId(e, e->images[3], 1);
}
extern "C" void WalkerState_IdleAlt(Walker *e) {
    e->steps = 3;
    e->SetRender(0);
    e->SetTick((TickFn)&Walker::SparkleTimerTick);
    e->SetEvent((EventFn)&Walker::OnLookEvent);
    SetEntitySpriteId(e, e->images[5], 1);
    LOOP_BETWEEN_MARKS(e, 0x02421405);
}
extern "C" void WalkerState_Turn(Walker *e) {
    SetEntityFacingDirection(e, 2);
    e->SetRender((TickFn)&Walker::Sway);
    e->SetTick((TickFn)&Walker::SparkleTick);
    e->SetEvent((EventFn)&Walker::OnTurnEvent);
    SetEntitySpriteId(e, e->images[2], 1);
    SetAnimationFrameIndex(e, 2);
}
extern "C" void WalkerState_RunDelay3(Walker *e) { e->steps = 3; WalkerState_Run(e); }
extern "C" void WalkerState_RunDelay2(Walker *e) { e->steps = 2; WalkerState_Run(e); }
extern "C" void WalkerState_RunDelay1(Walker *e) { e->steps = 1; WalkerState_Run(e); }
extern "C" void WalkerState_Run(Walker *e) {
    e->waitOneLoop = 1;
    e->SetRender((TickFn)&Walker::Follow);
    e->SetTick((TickFn)&Walker::SparkleTick);
    e->SetEvent((EventFn)&Walker::OnRunEvent);
    SetEntitySpriteId(e, e->images[0], 1);
    LOOP_BETWEEN_MARKS(e, 0x02421405);
}
extern "C" void StartAnimSequence4A(Entity *e) { StartAnimationSequence(e, walkSequenceA, 4); }
extern "C" void StartAnimSequence4B(Entity *e) { StartAnimationSequence(e, walkSequenceB, 4); }
extern "C" void StartAnimSequence4C(Entity *e) { StartAnimationSequence(e, walkSequenceC, 4); }

/* Follows a path, buzzing. */
struct Flyer : Enemy {
    u8 p110[0x10]; u32 *images; u16 stunned; s32 voice; /* 120, 124, 128 */
    ~Flyer();
    void FlyTick() asm("SoundEmitterTickCallback");
    void Fly() asm("EntityInitSoundEmitterState");
    void Recover() asm("EnemyStartMovingWithSound");
};
Flyer::~Flyer() { StopSPUVoice(voice); }
extern "C" void SoundEmitterStunnedTickCallback(Flyer *e) {
    if (e->stunned && --e->stunned == 0) EntitySetState(e, (TickFn)&Flyer::Recover);
    EntityUpdateCallback(e);
    CheckCollectibleOffscreen(e);
}
extern "C" s32 EntitySimpleEventPassthrough(Entity *e, u16 ev) {
    if (ev == EVT_ANIM_END) EntityProcessCallbackQueue(e);
    return 0;
}
void Flyer::Fly() {
    SetEvent((EventFn)&Flyer::OnEvent);
    SetTick((TickFn)&Flyer::FlyTick);
    SetEntitySpriteId(this, images[0], 1);
}
extern "C" void EnemyEnterSoundEmitterState(Flyer *e) {
    SetEntityFacingDirection(e, 2);
    e->SetEvent((EventFn)&Flyer::OnEnd);
    e->SetTick((TickFn)&Flyer::FlyTick);
    SetEntitySpriteId(e, e->images[1], 1);
    e->SetQueued((TickFn)&Flyer::Fly);
}

struct TimedShot : Entity { u8 p100[0xC]; TimedShot(s16 px, s16 py, u8 angle, s32 scale); };
/* Type 118 is green and bursts into three shots. */
struct JumpMonkey : Enemy {
    u8 phase, looks, bursts;                /* 110 */
    JumpMonkey(SpawnDef *s);
    void JumpTick() asm("JumpMonkeyTick");
    void WaitTick() asm("JumpMonkeyIdleTick");
    s32 OnLookEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWithCountdownToWalk");
    void Idle() asm("JumpMonkeyState_Idle");
    void Look() asm("JumpMonkeyState_IdleLook");
    void Jump() asm("JumpMonkeyState_Jump");
};
JumpMonkey::JumpMonkey(SpawnDef *s) : Enemy(s, jumpMonkeySprites) {
    bursts = 0;
    if (spawn->type == 118) {
        bursts = 1;
        ctx->SetColour(64, 200, 100);
    }
    solid = 1;
    SetRender((TickFn)&JumpMonkey::Sway);
    phase = spawn->group & 0x7F;
    if ((g_pGameState->frame & 0x7F) - phase < 2) EntitySetState(this, (TickFn)&JumpMonkey::Jump);
    else EntitySetState(this, (TickFn)&JumpMonkey::Idle);
    StandOnFloor();
}
extern "C" void JumpMonkeyTick(JumpMonkey *e);
void JumpMonkey::WaitTick() {
    if ((g_pGameState->frame & 0x7F) == phase) ProcessQueue();
    JumpTick();
}
void JumpMonkey::JumpTick() {
    Tick();
    if (gone && hit && bursts) {
        Point at;
        at.y = y;
        at.x = x;
        AddEntityToSortedRenderList(g_pGameState, new TimedShot(at.x, at.y, 0xA0, baseScaleX));
        AddEntityToSortedRenderList(g_pGameState, new TimedShot(at.x, at.y, 0xC0, baseScaleX));
        AddEntityToSortedRenderList(g_pGameState, new TimedShot(at.x, at.y, 0xE0, baseScaleX));
    }
}
s32 JumpMonkey::OnLookEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = Base(ev, from);
    if (ev == EVT_ANIM_END && --looks == 0) {
        SetAnimationFrameCallback(this, 0x20140828);
        SetEvent((EventFn)&JumpMonkey::OnEvent);
    }
    return result;
}
void JumpMonkey::Idle() {
    SetTick((TickFn)&JumpMonkey::WaitTick);
    SetEvent((EventFn)&JumpMonkey::OnEvent);
    SetEntitySpriteId(this, SPR_SKULL_NORM_JUMP_IDLE_1, 1);
    SetQueued((TickFn)&JumpMonkey::Jump);
}
void JumpMonkey::Look() {
    SetTick((TickFn)&JumpMonkey::WaitTick);
    looks = 3;
    SetEvent((EventFn)&JumpMonkey::OnLookEvent);
    SetEntitySpriteId(this, SPR_SKULL_NORM_JUMP_IDLE_LOOK_1, 1);
    SetQueued((TickFn)&JumpMonkey::Jump);
}
void JumpMonkey::Jump() {
    SetTick((TickFn)&JumpMonkey::JumpTick);
    SetEvent((EventFn)&JumpMonkey::OnEnd);
    SetEntitySpriteId(this, SPR_SKULL_NORM_JUMP_01, 1);
    if (rand() & 1) SetQueued((TickFn)&JumpMonkey::Look);
    else SetQueued((TickFn)&JumpMonkey::Idle);
}

/* Jumps out of holes and falls back. */
struct HoleMonkey : Enemy {
    s32 vy; u8 p114[2]; u16 yPart; u8 fell, other; /* 110, 116, 118 */
    HoleMonkey(SpawnDef *s);
    void FallTick() asm("EnemyDeathWithParticles");
    void WaitTick() asm("EntityTimerDeathWithParticles");
    void Fall() asm("EntityFallingGravityWithCollision");
    s32 OnJumpEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerSpawnParticle");
    void Idle() asm("JumpMonkey2State_Idle");
    void Jump() asm("JumpMonkey2State_JumpA");
    void Land() asm("JumpMonkey2State_JumpB");
};
HoleMonkey::HoleMonkey(SpawnDef *s) : Enemy(s, jumpMonkey2Sprites) {
    solid = 1;
    other = 0;
    EntitySetState(this, (TickFn)&HoleMonkey::Idle);
    StandOnFloor();
    fell = 0;
}
extern "C" void EnemyDeathWithParticles(HoleMonkey *e);
void HoleMonkey::WaitTick() {
    if (timer && --timer == 0) ProcessQueue();
    FallTick();
}
void HoleMonkey::FallTick() {
    Update();
    CollisionCheckWrapper(this, 2, EVT_DAMAGE, 0);
    if (!holder && CheckEntityBehindCamera(this)) {
        hit = 1;
        fell = 1;
    }
    if (hit) {
        if (holder) holder->Send(EVT_TOKEN_RELEASE, 0, this);
        if (spawn && (spawn->once & 1)) {
            spawn->flags &= ~1;
            spawn = 0;
        }
        g_pGameState->Send(EVT_GAME_NOTIFY, 0, this);
        if (!fell) SpawnCollectibleParticles(this, 0, -20);
    }
}
s32 HoleMonkey::OnJumpEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EVT_TOKEN_QUERY:
        hit = 1;
        if (from == holder) holder = 0;
        result = (s32)this;
        break;
    case EVT_SET_READY:
        hit = 1;
        break;
    case EVT_TOKEN_CLAIM:
        if (!holder) {
            holder = from;
            result = 1;
        }
        break;
    }
    if (ev == EVT_ANIM_END) ProcessQueue();
    if (ev == EVT_ANIM_FRAME && arg == 0x16287381) {
        Point pos;
        pos.x = x;
        pos.y = y + 31;
        AddEntityToSortedRenderList(g_pGameState, new Particle(SPR_SKULL_GUTS, pos, flipX, baseScaleX, 0x3D4, 0));
    }
    return result;
}
void HoleMonkey::Fall() {
    s16 before = y;
    Sway();
    if (frame >= 20) {
        y = before;
        s32 at = (y << 16) + yPart + vy;
        y = at >> 16;
        yPart = at;
        vy += 0x8000;
        if (vy > 0x80000) vy = 0x80000;
    }
    u8 landed = 0;
    if (y > before) {
        u8 tile = EntityApplyMovementCallbacks(this, x, y);
        if (tile == 0x65) {
            y = ((ToWorldY(y) & ~0xF) << 16) / scaleY - 1;
            landed = 1;
        } else if (tile && tile < 0x3C) {
            y = CalcEntityYFromTileHeight(this, tile, x, y);
            landed = 1;
        } else if (y > Unscale(g_pGameState->levelBottom, scaleY)) {
            hit = 1;
            fell = 1;
        }
        if (landed) EntitySetState(this, (TickFn)&HoleMonkey::Land);
    }
}
void HoleMonkey::Idle() {
    timer = 10;
    SetRender(0);
    SetTick((TickFn)&HoleMonkey::WaitTick);
    SetEvent((EventFn)&HoleMonkey::OnEvent);
    if (other) SetEntitySpriteId(this, SPR_SKULL_NORM_JUMP_IDLE_2_B, 1);
    else SetEntitySpriteId(this, SPR_SKULL_NORM_JUMP_IDLE_2, 1);
    SetQueued((TickFn)&HoleMonkey::Jump);
}
void HoleMonkey::Jump() {
    yPart = 0;
    vy = 0;
    other = !other;
    SetRender((TickFn)&HoleMonkey::Fall);
    SetTick((TickFn)&HoleMonkey::FallTick);
    SetEvent((EventFn)&HoleMonkey::OnJumpEvent);
    if (other) SetEntitySpriteId(this, SPR_SKULL_NORM_JUMP_2_A, 1);
    else SetEntitySpriteId(this, SPR_SKULL_NORM_JUMP_2_A_2, 1);
    SetAnimationLoopFrameIndex(this, 0x17);
    SetAnimationTargetFrameIndex(this, 0x18);
    SetAnimationFrameIndex(this, 0);
}
void HoleMonkey::Land() {
    SetRender(0);
    SetTick((TickFn)&HoleMonkey::FallTick);
    SetEvent((EventFn)&HoleMonkey::OnEnd);
    if (other) SetEntitySpriteId(this, SPR_SKULL_NORM_JUMP_2_B, 1);
    else SetEntitySpriteId(this, SPR_SKULL_NORM_JUMP_2_B_2, 1);
    SetQueued((TickFn)&HoleMonkey::Idle);
}

struct Shooter : Enemy {
    u8 shots, fireFrame;                    /* 110 */
    s32 OnShootEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerSpawnProjectile");
    void Shoot() asm("HeadShooterMonkeyState_Shoot");
    void Regrow() asm("HeadShooterMonkeyState_Regrow");
};
extern "C" void ShootMonkeyState_IdleHigh30(Shooter *e) {
    e->timer = 30;
    e->SetTick((TickFn)&Shooter::TimerTick);
    e->SetEvent((EventFn)&Shooter::OnEvent);
    SetEntitySpriteId(e, SPR_SKULL_NORM_SHOOT_HIGH_IDLE_1, 1);
}
extern "C" void ShootMonkeyState_IdleLow30(Shooter *e) {
    e->timer = 30;
    e->SetTick((TickFn)&Shooter::TimerTick);
    e->SetEvent((EventFn)&Shooter::OnEvent);
    SetEntitySpriteId(e, SPR_SKULL_NORM_SHOOT_LOW_IDLE_1, 1);
}
extern "C" void ShootMonkeyState_IdleHigh60(Shooter *e) {
    e->timer = 60;
    e->SetTick((TickFn)&Shooter::TimerTick);
    e->SetEvent((EventFn)&Shooter::OnEvent);
    SetEntitySpriteId(e, SPR_SKULL_NORM_SHOOT_HIGH_IDLE_1, 1);
}
extern "C" void ShootMonkeyState_IdleLow60(Shooter *e) {
    e->timer = 60;
    e->SetTick((TickFn)&Shooter::TimerTick);
    e->SetEvent((EventFn)&Shooter::OnEvent);
    SetEntitySpriteId(e, SPR_SKULL_NORM_SHOOT_LOW_IDLE_1, 1);
}
extern "C" void ShootMonkeyState_ShootHigh(Shooter *e) {
    e->fireFrame = 47;
    e->SetTick((TickFn)&Shooter::Tick);
    e->SetEvent((EventFn)&Shooter::OnShootEvent);
    SetEntitySpriteId(e, SPR_SKULL_NORM_SHOOT_HIGH_1, 1);
}
extern "C" void ShootMonkeyState_ShootLow(Shooter *e) {
    e->fireFrame = 20;
    e->SetTick((TickFn)&Shooter::Tick);
    e->SetEvent((EventFn)&Shooter::OnShootEvent);
    SetEntitySpriteId(e, SPR_SKULL_NORM_SHOOT_LOW_1, 1);
}
extern "C" void ShootMonkeyState_Raise(Shooter *e) {
    e->SetTick((TickFn)&Shooter::Tick);
    e->SetEvent((EventFn)&Shooter::OnEnd);
    SetEntitySpriteId(e, SPR_SKULL_NORM_SHOOT_LOW_RAISE, 1);
}
extern "C" void ShootMonkeyState_Lower(Shooter *e) {
    e->SetTick((TickFn)&Shooter::Tick);
    e->SetEvent((EventFn)&Shooter::OnEnd);
    SetEntitySpriteId(e, SPR_SKULL_NORM_SHOOT_HIGH_LOWER, 1);
}

extern "C" void StartAnimSequence3A(Entity *e) { StartAnimationSequence(e, shootSequenceA, 3); }
extern "C" void StartAnimSequence3B(Entity *e) { StartAnimationSequence(e, shootSequenceB, 3); }
extern "C" void StartAnimSequence9Frames(Entity *e) { StartAnimationSequence(e, shootSequenceC, 9); }

void Shooter::Regrow() {
    if (spawn->type == 0x2F) shots = 8;
    else shots = 3;
    SetEntitySpriteId(this, SPR_SKULL_NORM_SHOOT_HEAD_REGROW_1, 1);
    LOOP_BETWEEN_MARKS(this, 0x02421405);
    SetQueued((TickFn)&Shooter::Shoot);
}
void Shooter::Shoot() {
    if (spawn->type == 0x2F) shots = 8;
    else shots = 3;
    SetEntitySpriteId(this, SPR_SKULL_NORM_SHOOT_HEAD_1, 1);
    LOOP_BETWEEN_MARKS(this, 0x02421405);
    SetQueued((TickFn)&Shooter::Regrow);
}
extern "C" void HeadShooterMonkeyState_ShootFirst(Shooter *e) {
    e->shots = 1;
    SetEntitySpriteId(e, SPR_SKULL_NORM_SHOOT_HEAD_1, 1);
    LOOP_BETWEEN_MARKS(e, 0x02421405);
    e->SetQueued((TickFn)&Shooter::Regrow);
}

struct PathHazard : Entity {
    u8 p100[4]; void *path; u8 p108[8]; s32 voice; /* 104, 110 */
    ~PathHazard();
    void Follow() asm("EntityPathFollowerWithTriggerZone");
};
PathHazard::~PathHazard() { StopSPUVoice(voice); }
extern "C" void SoundEmitterIdleTickCallback(PathHazard *e) {
    UpdateEntitySoundPanning(e, e->voice);
    if (e->path && !e->render && g_pGameState->frame >= 170) e->SetRender((TickFn)&PathHazard::Follow);
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EVT_DAMAGE, 1);
}

struct PokeMonkey : Enemy {
    u8 phase, looks;                        /* 110 */
    void WaitTick() asm("ConditionalCollectibleTick");
    s32 OnLookEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerCountdownToWalkWithSprite");
    void Idle() asm("PokeMonkeyState_Idle");
    void Look() asm("PokeMonkeyState_IdleAlt");
    void Poke() asm("PokeMonkeyState_Poke");
};
void PokeMonkey::WaitTick() {
    if ((g_pGameState->frame & 0x7F) == phase) ProcessQueue();
    Tick();
}
void PokeMonkey::Idle() {
    SetTick((TickFn)&PokeMonkey::WaitTick);
    SetEvent((EventFn)&PokeMonkey::OnEvent);
    SetEntitySpriteId(this, SPR_SKULL_NORM_POKE_IDLE_1, 1);
    SetQueued((TickFn)&PokeMonkey::Poke);
}
void PokeMonkey::Look() {
    SetTick((TickFn)&PokeMonkey::WaitTick);
    looks = 3;
    SetEvent((EventFn)&PokeMonkey::OnLookEvent);
    SetEntitySpriteId(this, SPR_SKULL_NORM_POKE_IDLE_2, 1);
    LOOP_BETWEEN_MARKS(this, 0x02421405);
    SetQueued((TickFn)&PokeMonkey::Poke);
}
void PokeMonkey::Poke() {
    SetTick((TickFn)&PokeMonkey::Tick);
    SetEvent((EventFn)&PokeMonkey::OnEnd);
    SetEntitySpriteId(this, SPR_SKULL_NORM_POKE, 1);
    if (rand() & 1) SetQueued((TickFn)&PokeMonkey::Look);
    else SetQueued((TickFn)&PokeMonkey::Idle);
}
extern "C" void CollectibleFrameConditionalTick(PokeMonkey *e) {
    if (g_pGameState->frame % 152 == e->phase) {
        SetAnimationTargetFrameIndex(e, -1);
        SetAnimationLoopFrameIndex(e, 0);
        SetAnimationFrameIndex(e, 0);
        e->SetTick((TickFn)&PokeMonkey::Tick);
    }
    CollectibleTickCallback(e);
}

struct EatMonkey : Enemy {
    u8 laps, left; u16 wait;                /* 110, 112 */
    void EatTick() asm("InitEntityWithDeathSpawn");
    void WaitTick() asm("EntityTimerCountdownDeathSpawn");
    s32 OnEatEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerTimerCountdown");
    s32 OnRunEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerAnimationSwitch");
    void Pick() asm("EatMonkeyState_PickIdle");
    void Run() asm("EatMonkeyState_Run");
    void Turn() asm("EntitySetFacingRight");
};
extern "C" void EatMonkeyState_IdleEat(EatMonkey *e);
extern "C" void EatMonkeyState_Idle(EatMonkey *e);
void EatMonkey::WaitTick() {
    if (wait && --wait == 0) ProcessQueue();
    EatTick();
}
void EatMonkey::Pick() {
    if (rand() & 1) EatMonkeyState_IdleEat(this);
    else EatMonkeyState_Idle(this);
}
extern "C" void EatMonkeyState_Idle(EatMonkey *e) {
    e->wait = 60;
    e->SetTick((TickFn)&EatMonkey::WaitTick);
    e->SetEvent((EventFn)&EatMonkey::OnEvent);
    SetEntitySpriteId(e, SPR_SKULL_NORM_IDLE_03, 1);
    e->SetRender(0);
    if (e->laps) e->SetQueued((TickFn)&EatMonkey::Run);
    else e->SetQueued((TickFn)&EatMonkey::Pick);
}
void EatMonkey::Run() {
    left = laps;
    SetTick((TickFn)&EatMonkey::EatTick);
    SetEvent((EventFn)&EatMonkey::OnRunEvent);
    SetEntitySpriteId(this, SPR_SKULL_NORM_RUN_3, 1);
    SetRender(0);
    LOOP_BETWEEN_MARKS(this, FX_KLAY_FOOTSTEP_QUIET);
    SetQueued((TickFn)&EatMonkey::Pick);
    EntitySetCallback(this, (TickFn)&EatMonkey::Turn);
}
extern "C" void EntitySetFacingRight(Entity *e) { SetEntityFacingDirection(e, 2); }
extern "C" void EatMonkeyState_IdleEat(EatMonkey *e) {
    e->left = (rand() & 3) + 2;
    e->SetTick((TickFn)&EatMonkey::EatTick);
    e->SetEvent((EventFn)&EatMonkey::OnEatEvent);
    SetEntitySpriteId(e, SPR_SKULL_NORM_IDLE_EAT_03, 1);
    e->SetRender(0);
    LOOP_BETWEEN_MARKS(e, 0x02421405);
    if (e->laps) e->SetQueued((TickFn)&EatMonkey::Run);
    else e->SetQueued((TickFn)&EatMonkey::Pick);
}

/* A thrown ball that follows a table of offsets. */
struct ThrownBall : Entity {
    u8 step;                                /* 100 */
    ThrownBall(s16 px, s16 py);
    ~ThrownBall();
    void Follow() asm("ProjectilePathFollowerTick");
};
ThrownBall::ThrownBall(s16 px, s16 py) : Entity(SPR_OBJECT_BALL_COLLECT_ONE, 0x3DE, px, py, 1) {
    SetRender((TickFn)&ThrownBall::Follow);
    step = 0;
    SetupEntityScaleCallbacks(this);
}
ThrownBall::~ThrownBall() { }

struct HoverRobot : Enemy { Entity *part; u8 p114[4]; s32 voice; ~HoverRobot(); }; /* 110, 118 */
HoverRobot::~HoverRobot() {
    StopSPUVoice(voice);
    RemoveEntityFromAllLists(g_pGameState, part);
    part = 0;
}
extern "C" void CollectibleTickWithSoundPanning(HoverRobot *e) {
    UpdateEntitySoundPanning(e, e->voice);
    CollectibleTickCallback(e);
}

/* Kinds that add nothing to Enemy's destructor. */
struct FreeOnly : EntityBase { ~FreeOnly(); };
FreeOnly::~FreeOnly() { }
struct Kind1 : Enemy { ~Kind1(); };
Kind1::~Kind1() { }
struct Kind2 : Enemy { ~Kind2(); };
Kind2::~Kind2() { }
struct Kind3 : Enemy { ~Kind3(); };
Kind3::~Kind3() { }
struct Kind4 : Enemy { ~Kind4(); };
Kind4::~Kind4() { }
struct Kind5 : Enemy { ~Kind5(); };
Kind5::~Kind5() { }
struct Kind6 : Enemy { ~Kind6(); };
Kind6::~Kind6() { }
struct Kind7 : Enemy { ~Kind7(); };
Kind7::~Kind7() { }
struct Kind8 : Enemy { ~Kind8(); };
Kind8::~Kind8() { }
extern "C" void NopStub_80041424(void) { }
extern "C" void NopStub_8004142c(void) { }

/* EntityBase with its delete operator called, not inlined. */
struct Plain {
    u8 p00[0x18];
    void operator delete(void *p, unsigned n);
    virtual ~Plain();
};
Plain::~Plain() { }
void Plain::operator delete(void *p, unsigned n) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }
