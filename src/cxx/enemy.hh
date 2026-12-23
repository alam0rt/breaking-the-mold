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
    void Setup(SpawnDef *s) asm("Enemy_Setup");
    void Tick() asm("Enemy_Tick");
    void TimerTick() asm("TimedCollectibleTickCallback");
    void FinnTick() asm("Enemy_FinnTick");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("Enemy_OnEvent");
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from) asm("Enemy_OnEndEvent");
    void MovePath() asm("ApplyAnimationPositionOffsets");
    void DropFarAway() asm("Enemy_DropFarAway");
    void TakeZoneColour() asm("UpdateCollectibleTriggerZone");
    void ThrowPart() asm("Enemy_ThrowPart");
    void Explode(s16 dx, s16 dy) asm("Enemy_Explode");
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
    void SparkleTick() asm("Walker_SparkleTick");
    void SparkleTimerTick() asm("Walker_SparkleTimerTick");
    void Follow() asm("EntityGroundSnapWithAnimation");
    s32 OnBlinkEvent(u16 ev, s32 arg, Entity *from) asm("Walker_OnBlinkEvent");
    s32 OnLookEvent(u16 ev, s32 arg, Entity *from) asm("Walker_OnLookEvent");
    s32 OnTurnEvent(u16 ev, s32 arg, Entity *from) asm("Walker_OnTurnEvent");
    s32 OnRunEvent(u16 ev, s32 arg, Entity *from) asm("Walker_OnRunEvent");
    void WalkA() asm("Walker_WalkA");
    void WalkB() asm("Walker_WalkB");
    void WalkC() asm("Walker_WalkC");
    void Bob() asm("WalkerState_IdleBob");
    void IdleLong() asm("Walker_IdleLong");
    void IdleShort() asm("Walker_IdleShort");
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
    void Tick() asm("PathEnemy_Tick");
    void StunnedTick() asm("PathEnemy_StunnedTick");
    void Follow() asm("EntityFollowPathWithWrapping");
    void Fly() asm("PathEnemy_Fly");
    void Turn() asm("PathEnemy_Turn");
    void Recover() asm("PathEnemy_Recover");
    s32 OnRecoverEvent(u16 ev, s32 arg, Entity *from) asm("EntitySimpleEventPassthrough");
};
/* Type 118 is green and bursts into three shots. */
struct JumpMonkey : Enemy {
    u8 phase, looks, bursts;                /* 110 */
    JumpMonkey(SpawnDef *s);
    ~JumpMonkey();
    void JumpTick() asm("JumpMonkeyTick");
    void WaitTick() asm("JumpMonkeyIdleTick");
    s32 OnLookEvent(u16 ev, s32 arg, Entity *from) asm("JumpMonkey_OnLookEvent");
    void Idle() asm("JumpMonkeyState_Idle");
    void Look() asm("JumpMonkeyState_IdleLook");
    void Jump() asm("JumpMonkeyState_Jump");
};
/* Jumps out of holes and falls back. */
struct HoleMonkey : Enemy {
    s32 vy; u8 p114[2]; u16 yPart; u8 fell, other; /* 110, 116, 118 */
    HoleMonkey(SpawnDef *s);
    ~HoleMonkey();
    void FallTick() asm("HoleMonkey_FallTick");
    void WaitTick() asm("HoleMonkey_WaitTick");
    void Fall() asm("EntityFallingGravityWithCollision");
    s32 OnJumpEvent(u16 ev, s32 arg, Entity *from) asm("HoleMonkey_OnJumpEvent");
    void Idle() asm("HoleMonkey_Idle");
    void Jump() asm("JumpMonkey2State_JumpA");
    void Land() asm("HoleMonkey_Land");
};
/* Shoots high and low. A frozen one throws snowballs. */
struct SnoBlo : Enemy {
    u8 frozen, height;                      /* 110 */
    SnoBlo(SpawnDef *s);
    ~SnoBlo();
    s32 OnShootEvent(u16 ev, s32 arg, Entity *from) asm("SnoBlo_OnShootEvent");
    void ShootHigh() asm("SnoBlo_ShootHigh");
    void ShootLow() asm("SnoBlo_ShootLow");
    void ShootA() asm("SnoBlo_ShootA");
    void ShootB() asm("SnoBlo_ShootB");
    void ShootC() asm("SnoBlo_ShootC");
    void WaitHigh30() asm("SnoBlo_WaitHigh30");
    void WaitLow30() asm("SnoBlo_WaitLow30");
    void WaitHigh60() asm("SnoBlo_WaitHigh60");
    void WaitLow60() asm("SnoBlo_WaitLow60");
    void Raise() asm("SnoBlo_Raise");
    void Lower() asm("SnoBlo_Lower");
};
/* Throws bad dogs, three kinds in turn. */
struct HeadShooter : Enemy {
    u8 shots, which;                        /* 110 */
    HeadShooter(SpawnDef *s);
    ~HeadShooter();
    s32 OnThrowEvent(u16 ev, s32 arg, Entity *from) asm("HeadShooter_OnThrowEvent");
    void ShootFirst() asm("HeadShooterMonkeyState_ShootFirst");
    void Shoot() asm("HeadShooterMonkeyState_Shoot");
    void Regrow() asm("HeadShooterMonkeyState_Regrow");
};
struct PokeMonkey : Enemy {
    u8 phase, looks;                        /* 110 */
    PokeMonkey(SpawnDef *s);
    ~PokeMonkey();
    void WaitTick() asm("ConditionalCollectibleTick");
    s32 OnLookEvent(u16 ev, s32 arg, Entity *from) asm("PokeMonkey_OnLookEvent");
    void Idle() asm("PokeMonkeyState_Idle");
    void Look() asm("PokeMonkeyState_IdleAlt");
    void Poke() asm("PokeMonkeyState_Poke");
    void StartTick() asm("PokeMonkey_WaitToPoke");
};
/* Leaves its ball flying when it dies. */
struct EatMonkey : Enemy {
    u8 laps, left; u16 wait;                /* 110, 112 */
    EatMonkey(SpawnDef *s);
    ~EatMonkey();
    void EatTick() asm("EatMonkey_EatTick");
    void WaitTick() asm("EatMonkey_WaitTick");
    s32 OnEatEvent(u16 ev, s32 arg, Entity *from) asm("EatMonkey_OnEatEvent");
    s32 OnRunEvent(u16 ev, s32 arg, Entity *from) asm("EatMonkey_OnRunEvent");
    void Idle() asm("EatMonkeyState_Idle");
    void Pick() asm("EatMonkeyState_PickIdle");
    void Run() asm("EatMonkeyState_Run");
    void Turn() asm("EatMonkey_Turn");
    void Eat() asm("EatMonkeyState_IdleEat");
};
struct ThrownBall : Entity {
    u8 step;                                /* 100: in a table of offsets */
    ThrownBall(s16 px, s16 py);
    ~ThrownBall();
    void Follow() asm("ThrownBall_Follow");
};
/* Drops something, then sends a shot out to each side of it. */
struct HoverRobot : Enemy {
    Entity *part; Point dropped; s32 voice; /* 110, 114, 118 */
    HoverRobot(SpawnDef *s);
    ~HoverRobot();
    void Tick() asm("CollectibleTickWithSoundPanning");
    s32 OnShootEvent(u16 ev, s32 arg, Entity *from) asm("HoverRobot_OnShootEvent");
};
struct TimedMine : Enemy {
    u8 phase;                               /* 110 */
    TimedMine(SpawnDef *s);
    ~TimedMine();
    void WaitTick() asm("PokeMonkey_WaitToPoke");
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
