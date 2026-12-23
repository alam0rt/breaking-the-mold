/*
 * What goes about with the player: the halo, the Yellow Bird and the front of a
 * climbing pole.
 */
#ifndef PLAYER_PARTS_HH
#define PLAYER_PARTS_HH
#include "effects.hh"

/* The halo over the player's head, which saves them once. */
struct Halo : EntityBase {
    Entity *owner; s16 x, y; Star *star;    /* 1C, 20, 24 */
    s32 scale; u8 done;                     /* 28, 2C */
    Halo(Entity *o);
    ~Halo();
    void Follow() asm("FinnSubentityUpdatePositionFromParent");
    void Place() asm("FinnRenderCallback_ProjectToScreen");
    void Flush() asm("FinnDispatchGsEventOnFlag");
    void StartFall() asm("SetFinnPointerSmallFlag");
    void StartStar() asm("ArmFinnPointerTargetTimer");
    Star *GetStar() asm("GetFinnPointerTarget");
};
/* The part of a climbing pole that is drawn in front of the player. */
struct PoleFront : Entity {
    Player *player;                         /* 100 */
    PoleFront(Player *p);
    ~PoleFront();
    void Tick() asm("ClimbPoleTackOnTickCallback");
    void ShowFrame(s16 f) { if (frame != f) SetAnimationFrameIndex(this, f); }
    void SetGhost(u8 v) { ctx->ghost = v; }
};
/* The Yellow Bird, which flies behind the player's head until it is needed. */
struct PlayerBird : Entity {
    Player *owner; s32 vx, vy;              /* 100, 104, 108 */
    u8 still, show, shown, quiet;           /* 10C: still = frames without moving */
    PlayerBird(Player *p);
    ~PlayerBird();
    void Near() asm("FinnSubentityFollowWithDistanceCheck");
    void Chase() asm("EntityTick_FollowPlayerWithInterpolation");
    void Rest() asm("FinnSubState_SetIdleSpriteAndPause");
    void Turn() asm("FinnSubState_FaceRightAndAnimate");
    void Flap() asm("FinnSubState_AnimateAndQueueIdle");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("FinnSubEvent_ProcessQueueOnReady");
    void Leave() asm("ClearEntityStateFlag");
    void Come(u8 quiet) asm("SetEntityStateFlagWithValue");
};
#endif
