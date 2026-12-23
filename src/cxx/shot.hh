/*
 * Everything that is thrown or shot, by the player and at them.
 */
#ifndef SHOT_HH
#define SHOT_HH
#include "enemy.hh"

static inline void Remove(Entity *e) { g_pGameState->Send(EV_REMOVE, 0, e); }
static inline void Resize(Entity *e, s32 s) {
    if (s != 0x10000) {
        e->SetBaseScale(s);
        e->scaleX = s;
        e->scaleY = s;
        e->SetXform(&Placed::ScaleX);
        e->SetYform(&Placed::ScaleY);
    }
}

struct PlainShot : Entity {
    PlainShot(s16 px, s16 py, u8 left, s32 scale, u32 image);
    void Move();
    void Tick();
};
/* A bird that flies at an enemy. */
struct Phoenix : Entity {
    u8 turning, wander, angle, p103; s16 speed, p106; Entity *target; /* 100, 104, 108 */
    Phoenix(s16 px, s16 py, u8 left, s32 scale);
    ~Phoenix();
    void Move();
    void Tick();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    s32 OnTurnEvent(u16 ev, s32 arg, Entity *from);
    void Fly();
    void Turn();
    void FindTarget();
};
/* The Sno-Blo's shot, and a frozen one's snowball. */
struct DartShot : Entity {
    DartShot(s16 px, s16 py, u8 left, s32 scale);
    void Move();
    void Tick();
};
/* The green Jump Monkey's: turns after the player. */
struct TimedShot : Entity {
    u8 angle, p101; s16 speed; u8 straight, p105; u16 life; u8 gone; /* 100 .. 108: straight = frames before it steers */
    TimedShot(s16 px, s16 py, u8 a, s32 scale);
    void Move();
    void Tick();
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from);
    void GoOut();
    void Vanish();
};
struct Snowball : Entity {
    Snowball(s16 px, s16 py, u8 left, s32 scale);
    void Move();
    void Tick();
};
/* A dog that hops after the player. */
struct BadDog : Enemy {
    u8 angle, p111; s16 speed; u8 nextWait, wait; /* 110 .. 115 */
    BadDog(s16 px, s16 py, u8 left, u8 kind, s32 scale);
    void Tick();
    void Chase();
    void ShotA();
    void ShotB();
    void ShotC();
    void Idle();
    void Bite();
};

struct AimedShot : Entity {
    s32 vx, vy;                             /* 100, 104: 16.16 */
    AimedShot(s16 px, s16 py, s32 speedX, s32 speedY, s32 turn);
    void Move();
    void Tick();
};
/* Circles the player until its time runs out. */
struct HamsterShield : Entity {
    u8 linger, p101; s16 offX, offY; u16 life; u8 dead; /* 100 .. 108 */
    HamsterShield(u8 n);
    void Follow();
    void Tick();
    s32 OnMakeEvent(u16 ev, s32 arg, Entity *from);
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
};
struct FallShot : Entity {
    s32 vy; s16 vx;                         /* 100, 104 */
    FallShot(s16 px, s16 py, s16 speed);
    void Move();
    void Tick();
};
/* Super Willie: flies a fixed path, growing, and frees those he passes. */
struct WillieShot : Entity {
    s16 homeX, homeY; u8 step, p105; u16 wait; /* 100 .. 106 */
    WillieShot(s16 px, s16 py, u8 left);
    void Move();
    void Tick();
    void WaitTick();
};
/* The Shriney Guard's. */
struct SlideShot : Entity {
    s16 homeX, homeY, step;                 /* 100 .. 104 */
    SlideShot(s16 px, s16 py, u8 left);
    void Move();
    void Tick();
};
/* Joe-Head-Joe's three: eyeballs, fire, and a bubble to bounce on. */
struct RoundBall : Entity {
    s32 voice;                              /* 100: while it rolls */
    RoundBall(s16 px, s16 py, u8 left);
    ~RoundBall();
    void Tick();
    void RollTick();
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from);
    void Start();
    void Roll();
    void Burst();
    void Hide();
    void StopSound();
};

struct SpikyBall : Entity {
    u8 speed, p101[3]; s32 voice;           /* 100, 104 */
    SpikyBall(s16 px, s16 py, u8 left, u8 n);
    ~SpikyBall();
    void Move();
    void Tick();
};
struct SpecialBall : Entity {
    SpecialBall(s16 px, s16 py, u8 left);
    void Tick();
    s32 OnHitEvent(u16 ev, s32 arg, Entity *from);
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from);
    void Start();
    void Burst();
    void Gone();
};
/* Klogg's: a good one helps the player. */
struct SplitBall : Entity {
    s32 vy; u8 damage;                      /* 100, 104 */
    SplitBall(u32 image, s16 px, s16 py, u8 small);
    void Move();
    void Tick();
};
/* The player's drop in the fight with Klogg. */
struct FallingDrop : Entity {
    s32 vy;                                 /* 100 */
    FallingDrop(s16 px, s16 py);
    void Move();
    void Tick();
};
/* The Hover Robot's: bounces for a set time. */
struct SoftBall : Entity {
    s32 vy, vx; u8 left, p109; s16 life;    /* 100 .. 10A */
    SoftBall(s16 px, s16 py, u8 toLeft);
    void Move();
    void Tick();
};
#endif
