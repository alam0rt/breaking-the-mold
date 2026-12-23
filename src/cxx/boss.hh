/*
 * The five bosses, and what the Monkey Mage carries.
 */
#ifndef BOSS_HH
#define BOSS_HH
#include "enemy.hh"
#include "cues.hh"

/* Beating a boss: leave for the level it was guarding. */
static inline void BossBeaten(GameState *gs, u8 level) {
    gs->bonusLevel = 1;
    gs->bonusTarget = level;
}
/* The smoke that rises from the Mage's body. */
struct DeathSmoke : Entity {
    u8 done, p101[3];                       /* 100 */
    DeathSmoke(Point pos);
    void Tick();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
};

/* The bubble round the Mage. */
struct Shield : Entity {
    u8 off, glow;                           /* 100 */
    Shield(s16 px, s16 py);
    void Tick();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    void Show();
    void Hide();
    void Glow();
    /* The same as Show and Hide, for functions that have them inline. */
    void Appear() {
        ctx->visible = 1;
        off = 0;
        SetLoops(1);
        SetLoopByCue(CUE_LOOP_START);
        SetLastByCue(CUE_LOOP_END);
        SetFrame(0);
    }
    void Vanish() {
        off = 1;
        SetLastFrame(-1);
        SetFrameByCue(CUE_LOOP_END);
    }
};
/* The Monkey Mage's lightning staff. */
struct Staff : Entity {
    u8 count, gone, timer, p103; Entity *skull; /* 100 */
    s16 homeX, homeY; u8 fading, harm, p10E[2]; /* 108 */
    Staff(s16 px, s16 py);
    void Tick();
    void TimerTick();
    void LightTick();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    s32 OnCountEvent(u16 ev, s32 arg, Entity *from);
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from);
    void Idle();
    void Attack();
    void AttackWait();
    void Light();
    void Resume();
    void Hit();
    void GoHome() {
        SetBaseScale(0x10000);
        x = homeX;
        y = homeY;
    }
};
struct MonkeyMage : Enemy {
    u8 loops, touchHarm, open, p113;        /* 110 */
    Entity *skulls[6], *held; Staff *staff; Shield *shield; /* 114, 12C */
    u8 falls, step, steps, p13B; Point *path; /* 138 */
    u8 level, p141[3]; s32 voice;           /* 140 */
    MonkeyMage(SpawnDef *s);
    ~MonkeyMage();
    void Tick();
    void TimerTick();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    s32 OnIdleEvent(u16 ev, s32 arg, Entity *from);
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from);
    void Follow();
    void Idle();
    void Attack();
    void Hit();
    void Recover();
    void Dying();
    void Gone();
    void FallFront();
    void FallBack();
    void Beaten();
    void StopVoice();
    void TakeSkull();
};
/* The row of hearts for the boss. */
struct BossBar : Entity {
    u8 shown;                               /* 100 */
    BossBar(u32 sprite, s16 dy);
    void Tick();
};

/* In all of them: level = where to go once it is beaten. */
struct GlennYntis : Enemy {
    u8 level, loops, repeats, p113;         /* 110 */
    u16 wait; u8 piece, p117; s32 voice;    /* 114, 118 */
    GlennYntis(SpawnDef *s);
    ~GlennYntis();
    void IdleTick();
    s32 OnIdleEvent(u16 ev, s32 arg, Entity *from);
    s32 OnOpenEvent(u16 ev, s32 arg, Entity *from);
    s32 OnAttackEvent(u16 ev, s32 arg, Entity *from);
    s32 OnDyingEvent(u16 ev, u32 arg, Entity *from);
    void Idle();
    void AfterIdle();
    void Attacks();
    void PickAttack();
    void AttackA();
    void AttackB();
    void AttackC();
    void ShotLow();
    void ShotHigh();
    void Hurt();
    void Dying();
    void Beaten();
    void StopIdleSound();
    void StopHitSound();
};
struct ShrineyGuard : Enemy {
    u8 level, loops, wait, stun, rolls, open, p116[2]; /* 110 */
    s32 speed; u8 steps;                    /* 118 */
    ShrineyGuard(SpawnDef *s);
    void Tick();
    void IdleTick();
    void StunTick();
    void Move();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    s32 OnLoopEvent(u16 ev, s32 arg, Entity *from);
    s32 OnRollEvent(u16 ev, s32 arg, Entity *from);
    void Choose();
    void WindUp();
    void WindUpTwice();
    void NextRoll();
    void Roll();
    void Stop();
    void Spit();
    void Hurt();
    void Dying();
    void Beaten();
};
struct JoeHeadJoe : Enemy {
    u8 level, p111; u16 wait;               /* 110 */
    u8 ball, turn, hurt, walking; s32 voice; /* 114, 118 */
    JoeHeadJoe(SpawnDef *s);
    ~JoeHeadJoe();
    void Tick();
    void IdleTick();
    s32 OnEvent(u16 ev, u32 arg, Entity *from);
    s32 OnEndEvent(u16 ev, u32 arg, Entity *from);
    s32 OnDyingEvent(u16 ev, s32 arg, Entity *from);
    void Idle();
    void Walk();
    void PickAttack();
    void RollBall();
    void ThrowBall();
    void Hit();
    void Dying();
    void Beaten();
    void IdleVoiceOver();
    void WalkVoiceOver();
    void Turn();
    u8 TurnToPlayer();
};
/* Klogg stands on nothing, and is not an Enemy. */
/* One throw of Klogg's: what each hand throws, and where he goes next. */
struct KloggMove { u8 left, right, place; };
struct Klogg : Entity {
    SpawnDef *spawn; u16 timer; u8 level, move; /* 100 */
    s32 velX; u8 stage, p10D[3];            /* 108 */
    s32 voice; u8 piece, p115; u16 quiet;   /* 110 */
    Klogg(SpawnDef *s);
    ~Klogg();
    void Tick();
    void IdleTick();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from);
    s32 OnDyingEvent(u16 ev, u32 arg, Entity *from);
    void MoveToTarget();
    void Idle();
    void Move();
    void Throw();
    void Hit();
    void Dying();
    void Beaten();
    void Burst(s16 dx, s16 dy);
};
#endif
