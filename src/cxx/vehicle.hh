#ifndef CXX_VEHICLE_HH
#define CXX_VEHICLE_HH
/*
 * What the player is in the levels where they ride something. The order of the
 * classes matters: gcc writes their vtables out last class first.
 */
#include "game.hh"
#include "Game/asset_ids.h"

/* Every file from the HUD on has its own copy of this string (the secret ending's
   movie) before its constants. An inline function in a shared header leaves one
   behind even where nothing calls it. The body is a guess; only the string shows. */
static inline const char *SecretEndingMovie() { return "END2"; }

/* One sprite for each of the sixteen directions. */
#define GLIDE_HEADINGS \
    SPR_SUB_TRAVEL_01, SPR_SUB_TRAVEL_02, SPR_SUB_TRAVEL_03, SPR_SUB_TRAVEL_04, \
    SPR_SUB_TRAVEL_05, SPR_SUB_TRAVEL_06, SPR_SUB_TRAVEL_07, SPR_SUB_TRAVEL_08, \
    SPR_SUB_TRAVEL_09, SPR_SUB_TRAVEL_10, SPR_SUB_TRAVEL_11, SPR_SUB_TRAVEL_12, \
    SPR_SUB_TRAVEL_13, SPR_SUB_TRAVEL_14, SPR_SUB_TRAVEL_15, SPR_SUB_TRAVEL_16

struct Finn : Entity {
    Pad *input; Entity *driver; s32 velX; u8 hurt; s32 voice; /* 100, 104, 108, 10C, 110 */
    Finn(Pad *pad, s16 x, s16 y);
    ~Finn();
    void Tick() asm("FinnMainTickCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("FINN_CollisionHandler");
    s32 OnEventHurt(u16 ev, s32 arg, Entity *from) asm("FinnCollisionEventHandler");
    s32 OnEventJump(u16 ev, s32 arg, Entity *from) asm("FinnCollisionEventHandler_Alt");
    s32 OnEventDying(u16 ev, s32 arg, Entity *from) asm("FinnDamageEventHandler");
    void Move() asm("FINN_ApplyHorizontalVelocity");
    void Steer() asm("FinnStateIdle");
    void Drive() asm("FinnState_Spawn");
    void Hurt() asm("FinnSetTurnState");
    void Jump() asm("FinnSetInitState");
    void Die() asm("FinnSetActiveState");
    void EndLevel() asm("FinnAnimationEndCallback");
    void Update() asm("EntityUpdateCallback");
    Pad *GetInput() asm("FinnGetInput");
    void SetInput(Pad *pad) asm("FinnSetInput");
};
/* What is left of the player: throws debris, then ends the level. */
struct RunnDeath : Entity {
    void Animate() asm("ApplyAnimationPositionOffsets");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("BossCollision_SpawnDebrisAndLayers");
    RunnDeath(s16 x, s16 y);
};
struct Runn : Entity {
    Pad *input; s32 velY; u8 shooting; s32 voice;       /* 100, 104, 108, 10C */
    Runn(Pad *pad, s16 x, s16 y);
    ~Runn();
    void Tick() asm("EntityTick_ScaledSpriteWithSound");
    s32 OnEventIdle(u16 ev, s32 arg, Entity *from) asm("RunnEventHandler_TouchTrigger");
    s32 OnEventShoot(u16 ev, s32 arg, Entity *from) asm("RunnEventHandler_TriggerWithCallback");
    s32 OnEventDying(u16 ev, s32 arg, Entity *from) asm("RunnEventHandler_QueueProcess");
    void Move() asm("RunnVerticalMovementUpdate");
    void Steer() asm("RunnSteeringTick");
    void Idle() asm("RunnSetIdleState");
    void Shoot() asm("RunnSetInitState");
    void Die() asm("RunnSetActiveState");
    void Hide() asm("RunnAnimationEndCallback");
    void Update() asm("EntityUpdateCallback");
    void Animate() asm("ApplyAnimationPositionOffsets");
    Pad *GetInput() asm("RunnGetInput");
    void SetInput(Pad *pad) asm("RunnSetInput");
};
/* Waits, then slides off to the right. */
struct SoarLaunch : Entity {
    u8 countdown;                           /* 100 */
    SoarLaunch(s16 x, s16 y);
    void Tick() asm("FinnSpawnCountdownTickCallback");
    void MoveRight() asm("FinnExitMoveRightTickCallback");
};
/* What is left of the player: throws debris, then ends the level. */
struct SoarDeath : Entity {
    s16 ScaleX(s16 v) asm("ScaleXByEntityScale");
    s16 ScaleY(s16 v) asm("ScaleYByEntityScale");
    void Animate() asm("ApplyAnimationPositionOffsets");
    void Slide() asm("RunnRender_AnimOffsetWithSlide");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("RunnEvent_CutsceneDebrisAndLevel");
    SoarDeath(s16 x, s16 y);
};
struct Soar : Entity {
    Pad *input; s32 velX, velY, voice;      /* 100, 104, 108, 10C */
    s16 screenX; s32 lift;                  /* 110, 114 */
    u8 jumpTime, launchTime;                /* 118, 119 */
    u8 airborne, jumpBuffer, nextLevel, active; /* 11A, 11B, 11C, 11D */
    u16 leaveTimer, exitTimer;              /* 11E, 120 */
    u8 r, g, b;                             /* 122 */
    Soar(Pad *pad, s16 x, s16 y);
    ~Soar();
    s16 GroundY(u8 tile, s16 x, s16 y) asm("CalcEntityYFromTileCollision");
    u8 NearGround(u8 tile, s16 x, s16 y, s16 at) asm("CheckEntityNearTileY");
    void Tick() asm("PlatformTick_MainWithSoundAndTimers");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("PlatformEntityOnCollision");
    s32 OnEventQueue(u16 ev, s32 arg, Entity *from) asm("PlatformEvent_CollisionAndQueue");
    s32 OnEventDying(u16 ev, s32 arg, Entity *from) asm("PlatformEvent_QueueOnAnimReady");
    void AdvanceX() asm("FinnAdvanceXByVelocity");
    void Run() asm("PlatformEntityTickMoving");
    void RunAhead() asm("PlatformSpeedRampTick");
    void Fly() asm("RunnPhysicsAndTileCollisionTick");
    void Tumble() asm("RunnRender_ApplyGravityAndVelocity");
    void Steer() asm("PlatformEntityProcessInput");
    void CheckZones() asm("PlatformEntityCheckTriggerZones");
    void StartRun() asm("PlatformStateInit_ResumeWithSound");
    void StopSound() asm("PlatformState_StopSound");
    void Jump() asm("PlatformStateInit_BounceWithGravity");
    void Fall() asm("PlatformStateInit_IdleNoGravity");
    void Wait() asm("PlatformState_SetBounceAndHideSprite");
    void Drop() asm("SoarStateInit_BeginFlightMode");
    void Touchdown() asm("SoarState_BeginFlight");
    void EnableInput() asm("PlatformState_EnablePlayerInput");
    void Land() asm("PlatformStateInit_LandFromFlight");
    void Die() asm("RunnEntityDamageEffect");
    void EndLevel() asm("RunnState_DeathAdvanceLevel");
    void Leave() asm("EntityEnterAnimatedIdleState");
    void FadeOut() asm("PlatformStateInit_FadeAndTimer");
    void Update() asm("EntityUpdateCallback");
    void Animate() asm("ApplyAnimationPositionOffsets");
    Pad *GetInput() asm("SoarGetInput");
    void SetInput(Pad *pad) asm("SoarSetInput");
    u8 IsSolidTile(u8 tile) asm("SoarIsSolidTile");
};
struct Glide : Entity {
    Pad *input; s32 velX, velY;             /* 100, 104, 108 */
    s16 angle; u8 heading; s8 turn;         /* 10C, 10E, 10F */
    u8 thrusting, turning, timer, touching; /* 110, 111, 112, 113 */
    s32 voice;                              /* 114 */
    u8 exitTimer, exitLevel, fading;        /* 118, 119, 11A */
    Glide(Pad *pad, s16 x, s16 y);
    ~Glide();
    /* Which side of a diagonal tile the craft is on. */
    s32 AboveRising() asm("FinnSubtileTest_SumLt16");
    s32 BelowRising() asm("FinnSubtileTest_SumGe15");
    s32 BelowFalling() asm("FinnSubtileTest_DiffLt16");
    s32 AboveFalling() asm("FinnSubtileTest_DiffGe15");
    void Tick() asm("FinnMainTickHandler");
    void TickExit() asm("FinnTick_LevelExitCountdown");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("FinnEvent_DamageToDeathExplosion");
    s32 OnEventQueue(u16 ev, s32 arg, Entity *from) asm("FINNEventHandler_DeathExplosion");
    s32 OnEventDying(u16 ev, s32 arg, Entity *from) asm("FinnEvent_QueueOnAnimReady");
    void Move() asm("FinnVehicleMovementUpdate");
    void Steer() asm("FinnHandleInput");
    void TurnSprite() asm("FinnUpdateRotationSprite");
    void Fly() asm("FinnStateInit_SetSpriteByAngle");
    void Die() asm("FinnDeathExplosion");
    void EndLevel() asm("RunnState_SetAdvanceLevelAndHide");
    void Exit() asm("FinnStateInit_SetTimerAndTick");
    u8 IsBouncy(u8 *tile) asm("IsTileTypeSolidOrHazard");
    void CheckZones() asm("FinnCheckTriggerZones");
    void Throw(u16 dir, s32 speed) asm("SpawnAngledProjectile");
    void Update() asm("EntityUpdateCallback");
    Pad *GetInput() asm("GetFinnStateValue_800704F0");
    void SetInput(Pad *pad) asm("SetFinnStateValue_800704FC");
};

#endif
