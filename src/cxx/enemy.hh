#ifndef CXX_ENEMY_HH
#define CXX_ENEMY_HH
/*
 * The ordinary enemies, and what all enemies share: where they came from, who
 * has hold of them, and how they go away. boss.hh has the bosses, shot.hh what
 * gets thrown. Files using Puff need the Particle @symbol line.
 */
#include "game.hh"
#include "events.hh"

struct Enemy : Entity {
    SpawnDef *spawn; u16 timer; u8 hit, gone; /* 100 .. 107 */
    Entity *attacker;                       /* 108: the homing shot that picked this one */
    u8 harm, hasDebris, p10E[2];            /* 10C: harm goes with EV_HURT on touching the player; 2 = harmless */
    Enemy(SpawnDef *s, u32 image);
    Enemy(SpawnDef *s, u32 *images);
    Enemy(u32 image, s16 px, s16 py);
    Enemy(u32 *images, s16 px, s16 py);
    ~Enemy();
    void Setup(SpawnDef *s) asm("InitCollectibleEntity");
    void Tick() asm("CollectibleTickCallback");
    void TimerTick() asm("TimedCollectibleTickCallback");
    void FinnTick() asm("CollectibleTickFinnMode");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWalk");
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerIdle");
    void MovePath() asm("ApplyAnimationPositionOffsets");
    void DropFarAway() asm("CheckCollectibleOffscreen");
    void TakeZoneColour() asm("UpdateCollectibleTriggerZone");
    void ThrowPart() asm("SpawnProjectileEntityDef");
    void Explode(s16 dx, s16 dy) asm("SpawnCollectibleParticles");
    /* What being shot, stomped or picked as a target does to most of them. */
    s32 TakeEvent(u16 ev, Entity *from) {
        s32 result = 0;
        switch (ev) {
        case EV_SHOT:
            hit = 1;
            if (from == attacker) attacker = 0;
            result = (s32)this;
            break;
        case EV_STOMPED:
            hit = 1;
            break;
        case EV_CLAIM:
            if (!attacker) {
                attacker = from;
                result = 1;
            }
            break;
        }
        return result;
    }
    /* Come down onto the floor, if there is one below. */
    void StandOnFloor() {
        u8 tile = TileAt(x, y + 2);
        if (tile && tile < 0x3C) y = CalcEntityYFromTileHeight(this, tile, x, y + 2);
    }
    void LetGo() { if (attacker) attacker->Send(EV_GONE, 0, this); }
    void FreeSpawn() {
        if (spawn && (spawn->once & 1)) {
            spawn->flags &= ~1;
            spawn = 0;
        }
    }
    void Remove() { g_pGameState->Send(EV_REMOVE, 0, this); }
    void Puff(u32 image, s16 up) {
        Point pos;
        pos.x = x;
        pos.y = y - up;
        Particle *puff = new Particle(image, pos, flipX, baseScaleX, 0x3D4, 0);
        puff->ctx->SetBlend(1);
        g_pGameState->Add(puff);
    }
};

/* An ordinary walking skull. A hot one hurts while it glows. */
struct Walker : Enemy {
    u8 steps, waitOneLoop, wait, p113; u32 *images; /* 110, 114 */
    u8 canLook, hot, heat, phase, phaseLeft, sparkWait, blue; /* 118 */
    Walker(SpawnDef *s, u32 *pics, u8 hard, u8 b);
    ~Walker();
    void IdleTick() asm("WalkerIdleTick");
    void SparkleTick() asm("CollectibleSparkleTickCallback");
    void SparkleTimerTick() asm("TimedSparkleCollectibleTick");
    void Follow() asm("EntityGroundSnapWithAnimation");
    s32 OnBlinkEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWithRandomWalk");
    s32 OnLookEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWithDelayedWalk");
    s32 OnTurnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandler0x1001_1002_1008_V2");
    s32 OnRunEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandler0x1001_1002_1008");
    void WalkA() asm("StartAnimSequence4A");
    void WalkB() asm("StartAnimSequence4B");
    void WalkC() asm("StartAnimSequence4C");
    void Bob() asm("WalkerState_IdleBob");
    void IdleLong() asm("EntityStartWalkWithTimer0x2d");
    void IdleShort() asm("EntityStartWalkWithTimer10");
    void Idle() asm("WalkerState_Idle");
    void Blink() asm("WalkerState_IdleBlink");
    void Look() asm("WalkerState_IdleAlt");
    void Turn() asm("WalkerState_Turn");
    void Run3() asm("WalkerState_RunDelay3");
    void Run2() asm("WalkerState_RunDelay2");
    void Run1() asm("WalkerState_RunDelay1");
    void Run() asm("WalkerState_Run");
};
/* Follows a path, buzzing. It may turn round, or go round only once. */
struct PathEnemy : Enemy {
    Point home; Point *points; s16 count, along; /* 110 */
    u8 p11C, touchHarm, stuns; u32 *images; u16 stunned; /* 11C, 120, 124 */
    s32 voice; u8 closed, turns;            /* 128 */
    PathEnemy(SpawnDef *s, u32 *images, u8 hurts, u8 stun, u8 turn);
    ~PathEnemy();
    void Tick() asm("SoundEmitterTickCallback");
    void StunnedTick() asm("SoundEmitterStunnedTickCallback");
    void Follow() asm("EntityFollowPathWithWrapping");
    void Fly() asm("EntityInitSoundEmitterState");
    void Turn() asm("EnemyEnterSoundEmitterState");
    void Recover() asm("EnemyStartMovingWithSound");
    s32 OnRecoverEvent(u16 ev, s32 arg, Entity *from) asm("EntitySimpleEventPassthrough");
};
/* Type 118 is green and bursts into three shots. */
struct JumpMonkey : Enemy {
    u8 phase, looks, bursts;                /* 110 */
    JumpMonkey(SpawnDef *s);
    ~JumpMonkey();
    void JumpTick() asm("JumpMonkeyTick");
    void WaitTick() asm("JumpMonkeyIdleTick");
    s32 OnLookEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWithCountdownToWalk");
    void Idle() asm("JumpMonkeyState_Idle");
    void Look() asm("JumpMonkeyState_IdleLook");
    void Jump() asm("JumpMonkeyState_Jump");
};
/* Jumps out of holes and falls back. */
struct HoleMonkey : Enemy {
    s32 vy; u8 p114[2]; u16 yPart; u8 fell, other; /* 110, 116, 118 */
    HoleMonkey(SpawnDef *s);
    ~HoleMonkey();
    void FallTick() asm("EnemyDeathWithParticles");
    void WaitTick() asm("EntityTimerDeathWithParticles");
    void Fall() asm("EntityFallingGravityWithCollision");
    s32 OnJumpEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerSpawnParticle");
    void Idle() asm("JumpMonkey2State_Idle");
    void Jump() asm("JumpMonkey2State_JumpA");
    void Land() asm("JumpMonkey2State_JumpB");
};
/* Shoots high and low. A frozen one throws snowballs. */
struct SnoBlo : Enemy {
    u8 frozen, height;                      /* 110 */
    SnoBlo(SpawnDef *s);
    ~SnoBlo();
    s32 OnShootEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerSpawnProjectile");
    void ShootHigh() asm("ShootMonkeyState_ShootHigh");
    void ShootLow() asm("ShootMonkeyState_ShootLow");
    void ShootA() asm("StartAnimSequence3A");
    void ShootB() asm("StartAnimSequence3B");
    void ShootC() asm("StartAnimSequence9Frames");
    void WaitHigh30() asm("ShootMonkeyState_IdleHigh30");
    void WaitLow30() asm("ShootMonkeyState_IdleLow30");
    void WaitHigh60() asm("ShootMonkeyState_IdleHigh60");
    void WaitLow60() asm("ShootMonkeyState_IdleLow60");
    void Raise() asm("ShootMonkeyState_Raise");
    void Lower() asm("ShootMonkeyState_Lower");
};
/* Throws bad dogs, three kinds in turn. */
struct HeadShooter : Enemy {
    u8 shots, which;                        /* 110 */
    HeadShooter(SpawnDef *s);
    ~HeadShooter();
    s32 OnThrowEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerSpawnWalkingEnemy");
    void ShootFirst() asm("HeadShooterMonkeyState_ShootFirst");
    void Shoot() asm("HeadShooterMonkeyState_Shoot");
    void Regrow() asm("HeadShooterMonkeyState_Regrow");
};
struct PokeMonkey : Enemy {
    u8 phase, looks;                        /* 110 */
    PokeMonkey(SpawnDef *s);
    ~PokeMonkey();
    void WaitTick() asm("ConditionalCollectibleTick");
    s32 OnLookEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerCountdownToWalkWithSprite");
    void Idle() asm("PokeMonkeyState_Idle");
    void Look() asm("PokeMonkeyState_IdleAlt");
    void Poke() asm("PokeMonkeyState_Poke");
    void StartTick() asm("CollectibleFrameConditionalTick");
};
/* Leaves its ball flying when it dies. */
struct EatMonkey : Enemy {
    u8 laps, left; u16 wait;                /* 110, 112 */
    EatMonkey(SpawnDef *s);
    ~EatMonkey();
    void EatTick() asm("InitEntityWithDeathSpawn");
    void WaitTick() asm("EntityTimerCountdownDeathSpawn");
    s32 OnEatEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerTimerCountdown");
    s32 OnRunEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerAnimationSwitch");
    void Idle() asm("EatMonkeyState_Idle");
    void Pick() asm("EatMonkeyState_PickIdle");
    void Run() asm("EatMonkeyState_Run");
    void Turn() asm("EntitySetFacingRight");
    void Eat() asm("EatMonkeyState_IdleEat");
};
struct ThrownBall : Entity {
    u8 step;                                /* 100: in a table of offsets */
    ThrownBall(s16 px, s16 py);
    ~ThrownBall();
    void Follow() asm("ProjectilePathFollowerTick");
};
/* Drops something, then sends a shot out to each side of it. */
struct HoverRobot : Enemy {
    Entity *part; Point dropped; s32 voice; /* 110, 114, 118 */
    HoverRobot(SpawnDef *s);
    ~HoverRobot();
    void Tick() asm("CollectibleTickWithSoundPanning");
    s32 OnShootEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerSpawnMultipleProjectiles");
};
struct TimedMine : Enemy {
    u8 phase;                               /* 110 */
    TimedMine(SpawnDef *s);
    ~TimedMine();
    void WaitTick() asm("CollectibleFrameConditionalTick");
};
/* Flies past along a path. */
struct PathHazard : Entity {
    Point home; Point *points; s16 count, along; u8 dropped, p10D[3]; s32 voice; /* 100, 104, 108, 10C, 110 */
    PathHazard(SpawnDef *s);
    ~PathHazard();
    void Tick() asm("SoundEmitterIdleTickCallback");
    void Follow() asm("EntityPathFollowerWithTriggerZone");
};
/* Lets out a bad dog every two seconds, three kinds in turn. */
struct EnemySpawner : EntityBase {
    Point at; u16 wait, p22; SpawnDef *spawn; u8 kind; /* 1C, 20, 24, 28 */
    EnemySpawner(SpawnDef *s);
    ~EnemySpawner();
    void Tick() asm("EnemySpawnerTickCallback");
};
#endif
