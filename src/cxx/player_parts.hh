/*
 * What goes about with the player: the halo, the Yellow Bird and the front of a
 * climbing pole.
 */
#ifndef PLAYER_PARTS_HH
#define PLAYER_PARTS_HH
#include "effects.hh"

/* The part of a climbing pole that is drawn in front of the player. */
struct PoleFront : Entity {
    Player *player;                         /* 100 */
    PoleFront(Player *p);
    void Tick() asm("PoleFront_Tick");
    void ShowFrame(s16 f) { if (frame != f) SetFrame(f); }
    void SetGhost(u8 v) { ctx->ghost = v; }
};
/* What is left of the body when the head flies off. */
struct LeftBody : Entity { LeftBody(s16 px, s16 py, u8 left, s32 scale); };
/* The halo over the player's head, which saves them once. */
struct Halo : EntityBase {
    Entity *owner; s16 x, y; Star *star;    /* 1C, 20, 24 */
    s32 scale; u8 done;                     /* 28, 2C */
    Halo(Entity *o);
    ~Halo();
    void Follow() asm("Halo_Follow");
    void Place() asm("FinnRenderCallback_ProjectToScreen");
    void Flush() asm("FinnDispatchGsEventOnFlag");
    Star *GetStar() { return star; }
    void StartStar() { star->Start(); }
    void StartFall() { done = 1; }
};
/* The Yellow Bird, which flies behind the player's head until it is needed. */
struct PlayerBird : Entity {
    Player *owner; s32 vx, vy;              /* 100, 104, 108 */
    u8 still, show, shown, quiet;           /* 10C: still = frames without moving */
    PlayerBird(Player *p);
    void Near() asm("PlayerBird_Near");
    void Chase() asm("EntityTick_FollowPlayerWithInterpolation");
    void Rest() asm("PlayerBird_Rest");
    void Turn() asm("PlayerBird_Turn");
    void Flap() asm("PlayerBird_Flap");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("PlayerBird_OnEvent");
    void Leave() asm("ClearEntityStateFlag");
    void Come(u8 quiet) asm("SetEntityStateFlagWithValue");
};
#endif
