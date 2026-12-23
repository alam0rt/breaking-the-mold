/*
 * Everything that is thrown or shot, by the player and at them.
 */
#ifndef SHOT_HH
#define SHOT_HH
#include "enemy.hh"

static inline void Remove(Entity *e) { g_pGameState->Send(EV_REMOVE, 0, e); }
static inline void Resize(Entity *e, s32 s) {
    if (s != 0x10000) {
        e->SetSize(s);
        e->scaleX = s;
        e->scaleY = s;
        e->SetXform(&Placed::ScaleX);
        e->SetYform(&Placed::ScaleY);
    }
}

/* A bird that flies at an enemy. */
struct Phoenix : Entity {
    u8 turning, wander, angle, p103; s16 speed, p106; Entity *target; /* 100, 104, 108 */
    Phoenix(s16 px, s16 py, u8 left, s32 scale);
    ~Phoenix();
    void Move() asm("HomingProjectile_TrackTarget");
    void Tick() asm("EnemyAIUpdateWithRandomization");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEvent_ClearTargetOnDestroy");
    s32 OnTurnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandler_TokenReleaseAndQueueTick");
    void Fly() asm("PhoenixHandState_Fly");
    void Turn() asm("PhoenixHandState_Turn");
    void FindTarget() asm("FindNearestTargetEntity");
};
struct PlainShot : Entity {
    PlainShot(s16 px, s16 py, u8 left, s32 scale, u32 image);
    ~PlainShot();
    void Move() asm("EntityMoveHorizontalByFacing");
    void Tick() asm("ProjectileUpdateWithCleanup");
};
struct AimedShot : Entity {
    s32 vx, vy;                             /* 100, 104: 16.16 */
    AimedShot(s16 px, s16 py, s32 speedX, s32 speedY, s32 turn);
    ~AimedShot();
    void Move() asm("ProjectileApplyVelocity");
    void Tick() asm("EntityTickWithAutoDestroy");
};
/* Super Willie: flies a fixed path, growing, and frees those he passes. */
struct WillieShot : Entity {
    s16 homeX, homeY; u8 step, p105; u16 wait; /* 100 .. 106 */
    WillieShot(s16 px, s16 py, u8 left);
    ~WillieShot();
    void Move() asm("DeathAnimationTick");
    void Tick() asm("PlayerDeathGrowingTick");
    void WaitTick() asm("DelayedDeathTimerTick");
};
/* Circles the player until its time runs out. */
struct HamsterShield : Entity {
    u8 linger, p101; s16 offX, offY; u16 life; u8 dead; /* 100 .. 108 */
    HamsterShield(u8 n);
    ~HamsterShield();
    void Follow() asm("HudFollowPlayerPosition");
    void Tick() asm("ProjectileTickWithLifetime");
    s32 OnMakeEvent(u16 ev, s32 arg, Entity *from) asm("ProjectileKeyframeEventHandler");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("ProjectileZOrderCallback");
};
/* The player's drop in the fight with Klogg. */
struct FallingDrop : Entity {
    s32 vy;                                 /* 100 */
    FallingDrop(s16 px, s16 py);
    ~FallingDrop();
    void Move() asm("JoeHeadJoeApplyGravitySlow");
    void Tick() asm("JoeHeadJoeTickWithPlayerMessage");
};

/* A dog that hops after the player. */
struct BadDog : Enemy {
    u8 angle, p111; s16 speed; u8 nextWait, wait; /* 110 .. 115 */
    BadDog(s16 px, s16 py, u8 left, u8 kind, s32 scale);
    ~BadDog();
    void Tick() asm("EntityTick_WithParticleSpawn");
    void Chase() asm("HomingMissileTrackTarget");
    void ShotA() asm("BadDogState_Shot3");
    void ShotB() asm("BadDogState_Shot1");
    void ShotC() asm("BadDogState_Shot2");
    void Idle() asm("BadDogState_Idle");
    void Bite() asm("BadDogState_Bite");
};
/* The Sno-Blo's shot, and a frozen one's snowball. */
struct DartShot : Entity {
    DartShot(s16 px, s16 py, u8 left, s32 scale);
    ~DartShot();
    void Move() asm("MoveEntityForward5px");
    void Tick() asm("EnemyTickWithCollisionAndOffscreen");
};
struct Snowball : Entity {
    Snowball(s16 px, s16 py, u8 left, s32 scale);
    ~Snowball();
    void Move() asm("ProjectileMoveHorizontal");
    void Tick() asm("ProjectileEntityTick");
};
/* The Hover Robot's: bounces for a set time. */
struct SoftBall : Entity {
    s32 vy, vx; u8 left, p109; s16 life;    /* 100 .. 10A */
    SoftBall(s16 px, s16 py, u8 toLeft);
    ~SoftBall();
    void Move() asm("JoeHeadJoeApplyPhysicsWithBounce");
    void Tick() asm("JoeHeadJoeTickWithTimer");
};
/* The green Jump Monkey's: turns after the player. */
struct TimedShot : Entity {
    u8 angle, p101; s16 speed; u8 straight, p105; u16 life; u8 gone; /* 100 .. 108: straight = frames before it steers */
    TimedShot(s16 px, s16 py, u8 a, s32 scale);
    ~TimedShot();
    void Move() asm("HomingProjectileTick");
    void Tick() asm("EntityTick_CollisionWithTimerTransition");
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from) asm("EntityCollision_ProcessQueueOnly");
    void GoOut() asm("ProjectileEnterActiveState");
    void Vanish() asm("ProjectileDeactivate");
};
struct FallShot : Entity {
    s32 vy; s16 vx;                         /* 100, 104 */
    FallShot(s16 px, s16 py, s16 speed);
    ~FallShot();
    void Move() asm("JoeHeadJoeBallFallCallback");
    void Tick() asm("ProjectileTickWithCollision");
};

/* The Shriney Guard's. */
struct SlideShot : Entity {
    s16 homeX, homeY, step;                 /* 100 .. 104 */
    SlideShot(s16 px, s16 py, u8 left);
    ~SlideShot();
    void Move() asm("BouncingProjectileTick");
    void Tick() asm("EntityTickCollisionNotify");
};
/* Klogg's: a good one helps the player. */
struct SplitBall : Entity {
    s32 vy; u8 damage;                      /* 100, 104 */
    SplitBall(u32 image, s16 px, s16 py, u8 small);
    ~SplitBall();
    void Move() asm("JoeHeadJoeApplyGravity");
    void Tick() asm("JoeHeadJoeTickWithOffscreenCheck");
    void Fall() asm("JoeHeadJoeApplyGravitySlow");
};
/* Joe-Head-Joe's three: eyeballs, fire, and a bubble to bounce on. */
struct RoundBall : Entity {
    s32 voice;                              /* 100: while it rolls */
    RoundBall(s16 px, s16 py, u8 left);
    ~RoundBall();
    void MovePath() asm("ApplyAnimationPositionOffsets");
    void Tick() asm("EntityCollisionStateChange");
    void RollTick() asm("FallingSoundEntityTick");
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from) asm("JoeHeadJoeEventHandler");
    s32 OnNothing(u16 ev, s32 arg, Entity *from) asm("StubReturnZero");
    void Start() asm("JoeHeadJoeBallRegularInitState");
    void Roll() asm("JoeHeadJoeBallStartRolling");
    void Burst() asm("JoeHeadJoeState_EnterCollisionState");
    void Hide() asm("JoeHeadJoeState_HideAndNotifyGameState");
    void StopSound() asm("JoeHeadJoeBallStopSound");
};
struct SpikyBall : Entity {
    u8 speed, p101[3]; s32 voice;           /* 100, 104 */
    SpikyBall(s16 px, s16 py, u8 left, u8 n);
    ~SpikyBall();
    void Move() asm("JoeHeadJoeUpdatePosition");
    void Tick() asm("JoeHeadJoeTickWithSoundPanning");
};
struct SpecialBall : Entity {
    SpecialBall(s16 px, s16 py, u8 left);
    ~SpecialBall();
    void MovePath() asm("ApplyAnimationPositionOffsets");
    void Tick() asm("JoeHeadJoeTickWithCollision");
    void PlainTick() asm("EntityUpdateCallback");
    s32 OnHitEvent(u16 ev, s32 arg, Entity *from) asm("JoeHeadJoeEventWithStateTransition");
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from) asm("JoeHeadJoeEventHandler2");
    void Start() asm("JoeHeadJoeState_CollisionTick");
    void Burst() asm("JoeHeadJoeState_IdleAfterCollision");
    void Gone() asm("JoeHeadJoeClearChildFlag");
};
#endif
