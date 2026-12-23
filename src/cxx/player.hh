#ifndef PLAYER_HH
#define PLAYER_HH
#include "game.hh"
#include "events.hh"
#include "pad.hh"
/* Klaymen, as the player moves him on foot. */
struct Player : Entity {
    Pad *pInput; TickFn input; s32 carryX, velY, velX, cushion; u8 landingTimer, jumpBuf, bounceLock, jumpHold; s32 altSpeed, maxVel;
    u8 invuln, p129[3]; Entity *plat; s16 offX, offY; u8 shotQueued, isShooting; s16 shotY; u8 p138, fidgetShort; u16 fidgetLong; u8 timer13C, p13D[3]; Entity *poleFront; u16 phartHeadTimer; Point headPos; /* 146 */ u8 p14A[2]; Entity *headBody; u8 headR, headG, headB, headMode, headSmall, p155; s16 runTicks; u8 deathLoops, mustDie, rgb[3], savedR, savedG, savedB; s16 push, driftY; u8 bounces, p165; u16 wakeTimer;
    struct Halo *halo; struct PlayerBird *bird; u8 drifting, p171[3]; s32 soundHandle; u8 dying, glowStep, trailStep, blastStep, loops, tintHold, p17E[2]; u32 idleSprites[7]; u8 idleCount, lastIdle; Entity *attached; u8 attachedYOff, p1A5; s16 leadX, leadY, headLeadX, headLeadY; u8 keepTint, afterimages, tiny, fireHeads, levelExit, gameMode;
    Player(Pad *p, s16 px, s16 py, u8 hidden);
    ~Player();
    void SetPad(Pad *pad) { pInput = pad; }
    Pad *GetPad() { return pInput; }
    void SetTint(u8 r, u8 g, u8 b) {
        rgb[0] = r;
        rgb[1] = g;
        rgb[2] = b;
        ctx->SetColour(rgb[0], rgb[1], rgb[2]);
    }
    void GetTint(u8 *r, u8 *g, u8 *b) {
        *r = rgb[0];
        *g = rgb[1];
        *b = rgb[2];
    }
    void HandleInput() { if (input) (this->*input)(); }
    void SetInput(TickFn f) { input = f; }
    u8 IsSolidTile(u8 tile) { return IsSolid(tile); }
    void AfterimagesCheat() { afterimages = 1; }
    void TinyCheat() { tiny = 1; }
    void FireHeadsCheat() { fireHeads = 1; }
    /* ticks */
    void Tick();
    void CooldownTick();
    void SpinTick();
    void DebugTick();
    void WaitTick();
    void AttachedTick();
    void CountTick();
    void IdleTick();
    /* events; the Clip ones also go on to the queued state when the animation ends */
    s32 OnZoneTrigger(u16 ev, s32 arg, Entity *from);
    s32 OnStunned(u16 ev, s32 arg, Entity *from);
    s32 OnClipEnd(u16 ev, s32 arg, Entity *from);
    s32 OnEvent(u16 ev, s32 arg, Entity *from);
    s32 OnEventClip(u16 ev, s32 arg, Entity *from);
    s32 OnAirEvent(u16 ev, s32 arg, Entity *from);
    s32 OnAirEventClip(u16 ev, s32 arg, Entity *from);
    s32 OnPoleEvent(u16 ev, s32 arg, Entity *from);
    s32 OnPoleEventClip(u16 ev, s32 arg, Entity *from);
    s32 OnBounce(u16 ev, s32 arg, Entity *from);
    s32 OnFrame(u16 ev, s32 arg, Entity *from);
    s32 OnChuteClose(u16 ev, s32 arg, Entity *from);
    s32 OnPoleFall(u16 ev, s32 arg, Entity *from);
    s32 OnDead(u16 ev, s32 arg, Entity *from);
    s32 OnHead(u16 ev, s32 arg, Entity *from);
    s32 OnPhoenix(u16 ev, s32 arg, Entity *from);
    s32 OnRunStart(u16 ev, s32 arg, Entity *from);
    s32 OnShoot(u16 ev, s32 arg, Entity *from);
    s32 OnShootJumping(u16 ev, s32 arg, Entity *from);
    s32 OnWillie(u16 ev, s32 arg, Entity *from);
    s32 OnWillieRecover(u16 ev, s32 arg, Entity *from);
    s32 OnEnema(u16 ev, s32 arg, Entity *from);
    /* input */
    void IdleInput();
    void AirInput();
    void JumpInput();
    void PoleInput();
    void PoleMoveInput();
    void DebugInput();
    void DuckInput();
    void PushInput();
    void RunFastInput();
    void RunInput();
    void RunStartInput();
    u8 UsePowerup();
    void NoPowerup();
    /* movement */
    void AirMove();
    void GroundMove();
    void WalkMove();
    void WallMove();
    void FindIdleSprites();
    void StandOnPlatform();
    void WalkOnPlatform();
    void RidePlatform();
    void FollowPlatform();
    void StickToGround();
    void ElevatorMove();
    void PoleMove();
    void HitTile(u8 tile);
    void CheckTiles();
    s32 Headroom40();
    s32 Headroom41();
    s32 OnPoleTile();
    void LetGoOfPlatform();
    void PushedBy(Entity *enemy, s32 speed);
    s32 HurtBy(Entity *enemy);
    /* states: standing and running */
    void Idle();
    void IdleLookAround();
    void RandomIdle();
    void RunStart();
    void RunOutOfTurn();
    void Run();
    void RunFast();
    void RunStop();
    void RunStopUnused();
    void Turn();
    void PushWall();
    void PushWallRelease();
    void CrouchSlide();
    void Stunned();
    void GetUp();
    void WakeUp();
    void DuckDown();
    void DuckIdle();
    void DuckTurn();
    void DuckGetUp();
    /* states: in the air */
    void Jump();
    void Fall();
    void Land();
    void LandFromRide();
    void Bounce();
    void BounceJump();
    void ButtBounce();
    void ChuteOpen();
    void ChuteFloat();
    void ChuteTurn();
    void ChuteClose();
    void Elevator();
    /* states: shooting */
    void ShootStanding();
    void ShootRunning();
    void ShootDucking();
    void ShootJumping();
    void ContinueShootStandingFromAir();
    void ContinueShootStandingFromDuck();
    void ContinueShootStandingFromRun();
    void ContinueShootRunning();
    void ContinueShootDucking();
    void ContinueShootJumping();
    void Shoot();
    void ShowMuzzleFlash();
    /* states: on a pole */
    void GrabPole();
    void PoleIdle();
    void PoleUp();
    void PoleDown();
    void PoleStop();
    void PoleFall();
    void JumpOffPole();
    void DropPoleFront();
    /* states: hurt */
    void HurtState();
    void HurtStanding();
    void KnockedLeft();
    void KnockedRight();
    void KnockedUp();
    void BlownUpRight();
    void BlownDownRight();
    void BlownDown();
    void BlownDownLeft();
    void BlownUpLeft();
    void Die();
    void StartDying();
    /* states: powerups */
    void PhoenixHand();
    void PhartHead();
    void PhartHeadDone();
    void BackToBody();
    void UniverseEnema();
    void KillAllEnemies();
    void ShowGlow();
    void SuperWillie();
    void SuperWillieLand();
    void SuperWillieRecover();
    void SuperWillieDone();
    /* states: into and out of the level */
    void EnterLevel();
    void LeaveLevel();
    void ToExit();
    void ExitDone();
    void HideAndBounce();
    void DebugCamera();
    /* what a state calls when it ends */
    void ClearBounceFlag();
    void StopBouncingAndShooting();
    void StopShooting();
    void StopRunSound();
    void StopPoleSound();
    void LetGoOfPole();
    void NormalHitbox();
    void IdleHandlers();
    void HideGlow();
    /* the rest */
    void Setup(TickFn t, EventFn e, TickFn i, TickFn r, u32 image);
    void Shrink();
    void Unshrink();
    void ShowAttached(u32 sprite);
    void ShowDust(u8 sound);
    void RandomTint();
    s16 GroundY(u8 tile, s16 px, s16 py);
    u8 NearGround(u8 tile, s16 px, s16 py, s16 at);
    s16 SnapY(s16 v);
    s16 SnapDownX(s16 v);
    s16 SnapUpX(s16 v);
    s16 SnapDownY(s16 v);
    s32 IsLethal(u8 *t);
    u8 CanMove(u8 left);
};
/* Steps the states share. Not members: gcc would give the player file a copy of
   each, as it does for the ones in the class, and the game has none. */
static inline void SetHandlers(Player *const player, TickFn t, EventFn e, TickFn i, TickFn r) { player->SetTick(t); player->SetEvent(e); player->SetInput(i); player->SetRender(r); }
static inline u8 Lethal(Player *const player, u8 *t) {
    u8 v = *t;
    if ((u8)(v + 0x4B) < 3 || (v & 0xFF) == 0xC9 || (v & 0xFF) == 0xCB || (u8)(v + 0x23) < 3) {
        if (player->invuln != 0) { *t = 0x65; return 0; }
        return 1;
    }
    return 0;
}
/* The bottom of the tile under a point, or over one. */
static inline s16 SnapUp(Player *const player, s16 v) { return Unscale(player->TransformY(v) | 0xF, player->scaleY); }
static inline s32 SnapLeft(Player *const player, s16 v) { return (s16)(((player->TransformX(v) & ~0xF) << 16) / player->scaleX); }
/* The tile above (or below) the player's feet; a lethal one counts as open to an
   invulnerable player. */
static inline u8 TileFrom(Player *const player, s16 dy) {
    u8 tile = player->TileAt(player->x, player->y + dy);
    player->IsLethal(&tile);
    return tile;
}
static inline void Attach(Player *const player, u32 sprite) { player->ShowAttached(sprite); }
/* Can the player stand up or jump here? */
static inline u8 HasHeadroom(Player *const player) {
    u8 tile = player->TileAt(player->x, player->y - 0x40);
    player->IsLethal(&tile);
    return tile != 0x65;
}
static inline u8 IsPole(Player *const player, s16 dy) {
    u8 tile = player->TileAt(player->x, player->y + dy);
    player->IsLethal(&tile);
    return tile == 0x7D;
}
/* Any of the four shoulder buttons. */
static inline u8 PressedShoulder(Player *const player) {
    u8 any = 0;
    u16 pressed = player->pInput->pressed;
    if (pressed & PADL1) any = 1;
    else if (pressed & PADL2) any = 1;
    else if (pressed & PADR1) any = 1;
    else if (pressed & PADR2) any = 1;
    return any;
}
static inline void SetAllScales(Player *const player, s32 s) { player->scaleX = s; player->scaleY = s; player->baseScaleX = s; player->baseScaleY = s; }
static inline void SetTopSpeed(Player *const player) { if (player->pInput->held & runButton) player->maxVel = 0x38000; else player->maxVel = 0x28000; }
static inline void StopMoving(Player *const player) {
    player->maxVel = 0x28000;
    player->landingTimer = 0;
    player->bounceLock = 0;
    player->jumpHold = 0;
    player->altSpeed = 0;
    player->velX = 0;
    player->cushion = 0;
    player->timer13C = 0;
    player->carryX = 0;
    player->velY = 0;
}
static inline void LeavePlatform(Player *const player) {
    if (player->plat) {
        s16 speed = player->velY;
        if (player->scaleX == 0x8000) speed = speed >> 1;
        player->plat->Send(EV_RIDER_OFF, speed, player);
        player->plat = 0;
    }
}
static inline void LeavePlatformUnscaled(Player *const player) {
    if (player->plat) {
        s16 speed = player->velY;
        /* No code comes from these two: speed is 0 on the only path here. */
        if (player->flipX) speed = speed >> 1;
        if (PlainScaleX(player) == 0x8000) speed = speed >> 1;
        player->plat->Send(EV_RIDER_OFF, speed, player);
        player->plat = 0;
    }
}
#endif
