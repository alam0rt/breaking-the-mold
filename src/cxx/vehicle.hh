#ifndef CXX_VEHICLE_HH
#define CXX_VEHICLE_HH
/*
 * What the player is in the levels where they ride something. The order of the
 * classes matters: gcc writes their vtables out last class first.
 */
#include "game.hh"
#include "Game/asset_ids.h"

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
    void Tick();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    s32 OnEventHurt(u16 ev, s32 arg, Entity *from);
    s32 OnEventJump(u16 ev, s32 arg, Entity *from);
    s32 OnEventDying(u16 ev, s32 arg, Entity *from);
    void Move();
    void Steer();
    void Drive();
    void Hurt();
    void Jump();
    void Die();
    void EndLevel();
    Pad *GetInput();
    void SetInput(Pad *pad);
};
/* What is left of the player: throws debris, then ends the level. */
struct RunnDeath : Entity {
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    RunnDeath(s16 x, s16 y);
};
struct Runn : Entity {
    Pad *input; s32 velY; u8 shooting; s32 voice;       /* 100, 104, 108, 10C */
    Runn(Pad *pad, s16 x, s16 y);
    ~Runn();
    void Tick();
    s32 OnEventIdle(u16 ev, s32 arg, Entity *from);
    s32 OnEventShoot(u16 ev, s32 arg, Entity *from);
    s32 OnEventDying(u16 ev, s32 arg, Entity *from);
    void Move();
    void Steer();
    void Idle();
    void Shoot();
    void Die();
    void Hide();
    Pad *GetInput();
    void SetInput(Pad *pad);
};
/* Waits, then slides off to the right. */
struct SoarLaunch : Entity {
    u8 countdown;                           /* 100 */
    SoarLaunch(s16 x, s16 y);
    void Tick();
    void MoveRight();
};
/* What is left of the player: throws debris, then ends the level. */
struct SoarDeath : Entity {
    void Slide();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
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
    s16 GroundY(u8 tile, s16 x, s16 y);
    u8 NearGround(u8 tile, s16 x, s16 y, s16 at);
    void Tick();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    s32 OnEventQueue(u16 ev, s32 arg, Entity *from);
    s32 OnEventDying(u16 ev, s32 arg, Entity *from);
    void AdvanceX();
    void Run();
    void RunAhead();
    void Fly();
    void Tumble();
    void Steer();
    void CheckZones();
    void StartRun();
    void StopSound();
    void Jump();
    void Fall();
    void Wait();
    void Drop();
    void Touchdown();
    void EnableInput();
    void Land();
    void Die();
    void EndLevel();
    void Leave();
    void FadeOut();
    Pad *GetInput();
    void SetInput(Pad *pad);
    u8 IsSolidTile(u8 tile);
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
    s32 AboveRising();
    s32 BelowRising();
    s32 BelowFalling();
    s32 AboveFalling();
    void Tick();
    void TickExit();
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    s32 OnEventQueue(u16 ev, s32 arg, Entity *from);
    s32 OnEventDying(u16 ev, s32 arg, Entity *from);
    void Move();
    void Steer();
    void TurnSprite();
    void Fly();
    void Die();
    void EndLevel();
    void Exit();
    u8 IsBouncy(u8 *tile);
    void CheckZones();
    void Throw(u16 dir, s32 speed);
    Pad *GetInput();
    void SetInput(Pad *pad);
};

#endif
