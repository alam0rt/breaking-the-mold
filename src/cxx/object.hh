/*
 * Things placed in the levels that are neither enemies, pickups nor platforms:
 * fire, bubbles, teleporters, birds, text boxes and sounds.
 */
#ifndef OBJECT_HH
#define OBJECT_HH
#include "enemy.hh"

/* A sprite that does nothing. */
struct Decoration : Entity {
    SpawnDef *spawn;                        /* 100 */
    Decoration(SpawnDef *s);
    ~Decoration();
    void Tick() asm("EntityOffscreenParentCleanupTick");
};
struct TextBox : Entity {
    SpawnDef *spawn; Entity *back; u8 phase, read, step; /* 100, 104, 108 */
    TextBox(SpawnDef *s);
    ~TextBox();
    void Tick() asm("TextBoxTickCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("StubReturnZero");
    s32 IsGone() {
        s32 gone = 0;
        if ((g_pGameState->frame & 3) == phase && IsOffScreen()) {
            if (!spawn) gone = 1;
            else if (g_pGameState->IsOffScreen(spawn)) gone = 1;
        }
        return gone;
    }
};

/* Flares up every 80 frames. */
struct FireBall : Entity {
    SpawnDef *spawn;                        /* 100 */
    FireBall(SpawnDef *s);
    ~FireBall();
    void WaitTick() asm("EntityTimedStateSwitchTick");
    void BurnTick() asm("EntityUpdateWithCollisionOffscreen");
    void DropFarAway() asm("CheckAndDisableChildEntityOffscreen");
    void DropOffscreen() asm("CheckAndDisableChildEntityOffscreen");
};
/* Smokes, then blasts fire up a number of times, depending on its type. */
struct FireVent : Entity {
    u32 *images; u8 loops, odd, p106[2]; SpawnDef *spawn; Point off; /* 100, 104, 108, 10C */
    FireVent(SpawnDef *s, u32 *pics);
    ~FireVent();
    void WaitTick() asm("EntityConditionalActivateTick");
    void SmokeTick() asm("EntityUpdateWithSpawnDataCheck");
    void BurnTick() asm("EntityUpdateWithCollisionSpawnCheck");
    void DropFarAway() asm("CheckAndDisableSpawnDataOffscreen");
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from) asm("EntitySimpleEventPassthrough_V2");
    s32 OnBurnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventTimerCountdownWithGameState");
    void Hide() asm("EntityHideAndDisable");
    void Smoke() asm("EntityShowAndActivate");
    void Burn() asm("InitEntityWithTypeBasedTimer");
    void GoOut() asm("InitPlatformEntityState");
    void DropOffscreen() asm("CheckAndDisableSpawnDataOffscreen");
};
/* Shoots out to one side; the first one sets off a second in front of it. */
struct SideBlast : Entity {
    u8 second, done, p102[2]; SpawnDef *spawn; /* 100, 104 */
    SideBlast(SpawnDef *s, u8 isSecond);
    ~SideBlast();
    void WaitTick() asm("PlatformTimerTickCallback");
    void BurnTick() asm("PlatformCollisionTickCallback");
    void DropFarAway() asm("CheckAndDisableSpawnRefOffscreen");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("PlatformEventHandlerSpawnEffect");
    void Burn() asm("PlatformShowAndActivate");
    void Hide() asm("PlatformHideAndDisable");
    void DropOffscreen() asm("CheckAndDisableSpawnRefOffscreen");
};
/* Burns for 30 frames, then moves on to the right. */
struct FireWall : Entity {
    SpawnDef *spawn; u8 timer;              /* 100, 104 */
    FireWall(SpawnDef *s);
    ~FireWall();
    void WaitTick() asm("TimedEntityTickCallback");
    void BurnTick() asm("TimedEntityTickCallbackWithCollision");
    void MoveTick() asm("EntityUpdateWithCollisionWrapper");
    s32 OnBurnEvent(u16 ev, s32 arg, Entity *from) asm("SwitchEventHandler_SetGameFlag");
    void Drift() asm("EntityIncrementWorldX");
    void Hide() asm("EntityHideWithTimer");
    void Burn() asm("InitSwitchActivatedState");
    void Move() asm("InitSwitchMovingState");
};
/* To bounce on. Bursts, and comes back after five seconds. */
struct Bubble : Entity {
    SpawnDef *spawn; Point home; Point *points; s16 count, along; u16 timer; /* 100, 104, 108, 10C .. 110 */
    Bubble(SpawnDef *s);
    ~Bubble();
    void Tick() asm("EntityTick_CollisionWithCleanup");
    void HiddenTick() asm("HazardTimerTickCallback");
    void DropFarAway() asm("EntityOffScreenChildCleanup");
    void Follow() asm("EntityPathMovementUpdate");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("HazardEventHandler_0x1001");
    s32 OnGrowEvent(u16 ev, s32 arg, Entity *from) asm("HazardEventHandler_0x1001_V2");
    s32 OnBurstEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventPassthrough_Event2");
    void Idle() asm("BounceClay_IdleState");
    void Burst() asm("BounceClay_DestroyingState");
    void Hide() asm("BounceClay_HiddenState");
    void Grow() asm("HazardActiveState");
    void DropOffscreen() asm("EntityOffScreenChildCleanup");
};

/* The way in. Those of types 0x68 and 0x69 lead to bonus rooms and only open
 * once three Swirly Qs or three 1970 icons have been collected. */
struct TeleporterIn : Entity {
    SpawnDef *spawn; Entity *sign; s32 size; u8 left, flashed, faded; /* 100, 104, 108, 10C */
    TeleporterIn(SpawnDef *s);
    ~TeleporterIn();
    void Tick() asm("TeleporterTickCallback");
    void PlainTick() asm("EntityUpdateCallback");
    void LeaveTick() asm("TeleporterActivateTickCallback");
    s32 OnEndEvent(u16 ev, s32 arg, Entity *from) asm("TeleporterEventPassthrough_Event2");
    void Swallow() asm("TeleporterActivate");
    void Leave() asm("InitTeleporterActivatingState");
};
/* The way out: fades in, then lets the player drop out. */
struct TeleporterOut : Entity {
    u8 left, p101[3]; s32 size; Entity *glow; /* 100, 104, 108 */
    TeleporterOut(s16 px, s16 py, s32 scale);
    ~TeleporterOut();
    void Tick() asm("TeleporterTransitionTickCallback");
    void PlainTick() asm("EntityUpdateCallback");
    s32 OnBurstEvent(u16 ev, s32 arg, Entity *from) asm("TeleporterPortalEventHandler");
    void Burst() asm("TeleporterExitState");
};

/* The electric beam between two things: a sprite turned and stretched to reach
 * from one to the other. */
struct ElectroBeam : Entity {
    Entity *from, *to; Point fromOff, toOff; u8 gone, squash; /* 100 .. 111 */
    ElectroBeam(u32 image, s16 z);
    ~ElectroBeam();
    void Tick() asm("TrackerEntityTickCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandler_SetFlag0x110");
    void SetEnd(Point p) { toOff = p; }
};

/* The birds: harmless at full size, dangerous to a shrunken player. */
struct SmallBird : Enemy {
    u8 delay;                               /* 110 */
    SmallBird(SpawnDef *s);
    ~SmallBird();
    void Tick() asm("CollectibleScaledTickCallback");
    void Follow() asm("EntityGroundSnapMovementCallback");
    s32 OnRunEvent(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWalkWithTimer");
    void Idle() asm("SmallBirdState_Idle");
    void Turn() asm("SmallBirdState_Turn");
    void Run() asm("SmallBirdState_Run");
    void WalkA() asm("StartAnimSequence13Frames");
    void WalkB() asm("StartAnimSequence7Frames");
    void Run1() asm("SmallBirdState_RunDelay1");
    void Run2() asm("SmallBirdState_RunDelay2");
    void Run3() asm("SmallBirdState_RunDelay3");
};
struct FlyingBird : Enemy {
    Point home; Point *points; s32 voice; s16 count, along; /* 110, 114, 118, 11C, 11E */
    FlyingBird(SpawnDef *s);
    ~FlyingBird();
    void Tick() asm("FinnModeCollectibleTickCallback");
    void Follow() asm("EnemyPathFollowWithFacingFlip");
    void Fly() asm("FlyingBirdState_Fly");
    void Turn() asm("FlyingBirdState_Turn");
};

/* Lets something small drift past every second or so. */
struct DriftSource : EntityBase {
    Point at; u16 wait, p22; SpawnDef *spawn; s32 parallaxX, parallaxY; /* 1C, 20, 24, 28 */
    DriftSource(SpawnDef *s);
    ~DriftSource();
    void Tick() asm("SpawnerEntityTickCallback");
};
struct SoundSpot : EntityBase {
    SpawnDef *spawn; s32 voice; s16 x;      /* 1C, 20, 24 */
    SoundSpot(SpawnDef *s);
    ~SoundSpot();
    void Tick() asm("SoundEmitterWithPanningTick");
};
#endif
