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
    void Tick() asm("PlayerTickCallback");
    void CooldownTick() asm("PlayerState_CooldownTick");
    void SpinTick() asm("PlayerState_FallWithRotation");
    void DebugTick() asm("PlayerState_DebugCameraTick");
    void WaitTick() asm("PlayerState_QueuedCallbackTimer");
    void AttachedTick() asm("PlayerState_UpdateAttachedEntity");
    void CountTick() asm("PlayerState_FrameCountTick");
    void IdleTick() asm("PlayerState_IdleRandom");
    /* events; the Clip ones also go on to the queued state when the animation ends */
    s32 OnZoneTrigger(u16 ev, s32 arg, Entity *from) asm("PlayerEvent_ZoneTriggerHandler");
    s32 OnStunned(u16 ev, s32 arg, Entity *from) asm("Player_OnStunned");
    s32 OnClipEnd(u16 ev, s32 arg, Entity *from) asm("Player_OnClipEnd");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("PlayerEntityEventHandler");
    s32 OnEventClip(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_EventHandlerWithQueue");
    s32 OnAirEvent(u16 ev, s32 arg, Entity *from) asm("PlayerEntityCollisionHandler");
    s32 OnAirEventClip(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_CollisionHandlerWithQueue");
    s32 OnPoleEvent(u16 ev, s32 arg, Entity *from) asm("PlayerEntityEventHandlerAlt");
    s32 OnPoleEventClip(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_EventHandlerAltWithQueue");
    s32 OnBounce(u16 ev, s32 arg, Entity *from) asm("PlayerBounceCallback");
    s32 OnFrame(u16 ev, s32 arg, Entity *from) asm("Player_OnFrame");
    s32 OnChuteClose(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_ChuteCloseEventHandler");
    s32 OnPoleFall(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_ClimbPoleFallEventHandler");
    s32 OnDead(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_DeathDebrisSpawner");
    s32 OnHead(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_PhartHeadEventHandler");
    s32 OnPhoenix(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_PhoenixHandEventHandler");
    s32 OnRunStart(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_RunStartEventHandler");
    s32 OnShoot(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_ShootEventHandler");
    s32 OnShootJumping(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_ShootJumpingEventHandler");
    s32 OnWillie(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_SuperWillieEventHandler");
    s32 OnWillieRecover(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_SuperWillieRecoverEventHandler");
    s32 OnEnema(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_UniverseEnemaEventHandler");
    /* input */
    void IdleInput() asm("PlayerCallback_IdleInputHandler");
    void AirInput() asm("PlayerCallback_JumpInputAndCounters");
    void JumpInput() asm("Player_JumpInput");
    void PoleInput() asm("PlayerCallback_ClimbPoleInputHandler");
    void PoleMoveInput() asm("PlayerCallback_ClimbPoleMoveInputHandler");
    void DebugInput() asm("PlayerCallback_DebugCameraInput");
    void DuckInput() asm("PlayerCallback_DuckInputHandler");
    void PushInput() asm("PlayerCallback_PushWallInputHandler");
    void RunFastInput() asm("PlayerCallback_RunFastInputHandler");
    void RunInput() asm("PlayerCallback_RunInputHandler");
    void RunStartInput() asm("PlayerCallback_RunStartInputHandler");
    u8 UsePowerup() asm("TryActivatePowerup");
    void NoPowerup() asm("Player_NoPowerup");
    /* movement */
    void AirMove() asm("Player_AirMove");
    void GroundMove() asm("PlayerCallback_HandleMovementAndCollision");
    void WalkMove() asm("PlayerCallback_WalkingCollisionHandler");
    void WallMove() asm("PlayerCallback_HorizontalWallCollision");
    void FindIdleSprites() asm("InitPlayerSpriteAvailability");
    void StandOnPlatform() asm("Player_StandOnPlatform");
    void WalkOnPlatform() asm("PlayerCallback_WalkingOnPlatform");
    void RidePlatform() asm("PlayerCallback_RidingPlatformPhysics");
    void FollowPlatform() asm("PlayerCallback_PlatformFollowUpdate");
    void StickToGround() asm("PlayerCallback_VerticalCollisionCheck");
    void ElevatorMove() asm("PlayerCallback_ElevatorPhysics");
    void PoleMove() asm("PlayerCallback_ClimbPolePhysics");
    void HitTile(u8 tile) asm("Player_HitTile");
    void CheckTiles() asm("PlayerProcessTileCollision");
    s32 Headroom40() asm("CheckCollisionAbove40");
    s32 Headroom41() asm("CheckCollisionAbove41");
    s32 OnPoleTile() asm("CheckCollisionBelow1");
    void LetGoOfPlatform() asm("Player_LetGoOfPlatform");
    void PushedBy(Entity *enemy, s32 speed) asm("CheckPlayerHitByEnemy");
    s32 HurtBy(Entity *enemy) asm("PlayerProcessEnemyHit");
    /* states: standing and running */
    void Idle() asm("PlayerStateInit_Idle");
    void IdleLookAround() asm("PlayerState_IdleLookAround");
    void RandomIdle() asm("PlayerState_PlayRandomIdleAnimation");
    void RunStart() asm("PlayerStateInit_RunStart");
    void RunOutOfTurn() asm("PlayerStateInit_RunStartFromTurn");
    void Run() asm("PlayerStateInit_Run");
    void RunFast() asm("PlayerStateInit_RunFast");
    void RunStop() asm("PlayerStateInit_RunStop");
    void RunStopUnused() asm("PlayerStateInit_RunStopUnused");
    void Turn() asm("PlayerStateInit_Turn");
    void PushWall() asm("PlayerStateInit_PushWall");
    void PushWallRelease() asm("PlayerStateInit_PushWallRelease");
    void CrouchSlide() asm("PlayerStateInit_CrouchSlide");
    void Stunned() asm("PlayerStateInit_TripStunned");
    void GetUp() asm("PlayerStateInit_TripGetUp");
    void WakeUp() asm("PlayerStateInit_WakeUp");
    void DuckDown() asm("PlayerStateInit_DuckDown");
    void DuckIdle() asm("PlayerStateInit_DuckIdle");
    void DuckTurn() asm("PlayerStateInit_DuckTurn");
    void DuckGetUp() asm("PlayerStateInit_DuckGetUp");
    /* states: in the air */
    void Jump() asm("PlayerStateInit_Jump");
    void Fall() asm("PlayerStateInit_Fall");
    void Land() asm("PlayerStateInit_Land");
    void LandFromRide() asm("PlayerState_LandingFromRide");
    void Bounce() asm("PlayerStateInit_BounceActive");
    void BounceJump() asm("PlayerStateInit_BounceJumpAnimation");
    void ButtBounce() asm("PlayerStateInit_ButtBounce");
    void ChuteOpen() asm("PlayerStateInit_ChuteOpen");
    void ChuteFloat() asm("PlayerStateInit_ChuteFloat");
    void ChuteTurn() asm("PlayerStateInit_ChuteTurn");
    void ChuteClose() asm("PlayerStateInit_ChuteClose");
    void Elevator() asm("PlayerStateInit_Elevator");
    /* states: shooting */
    void ShootStanding() asm("PlayerStateInit_ShootStanding");
    void ShootRunning() asm("PlayerStateInit_ShootRunning");
    void ShootDucking() asm("PlayerStateInit_ShootDucking");
    void ShootJumping() asm("PlayerStateInit_ShootJumping");
    void ContinueShootStandingFromAir() asm("PlayerStateInit_ContinueShootStandingFromAir");
    void ContinueShootStandingFromDuck() asm("PlayerStateInit_ContinueShootStandingFromDuck");
    void ContinueShootStandingFromRun() asm("PlayerStateInit_ContinueShootStandingFromRun");
    void ContinueShootRunning() asm("PlayerStateInit_ContinueShootRunning");
    void ContinueShootDucking() asm("PlayerStateInit_ContinueShootDucking");
    void ContinueShootJumping() asm("PlayerStateInit_ContinueShootJumping");
    void Shoot() asm("PlayerFireProjectile");
    void ShowMuzzleFlash() asm("PlayerSpawnMuzzleFlash");
    /* states: on a pole */
    void GrabPole() asm("PlayerStateInit_ClimbPoleLand");
    void PoleIdle() asm("PlayerStateInit_ClimbPoleIdle");
    void PoleUp() asm("PlayerStateInit_ClimbPoleUp");
    void PoleDown() asm("PlayerStateInit_ClimbPoleDown");
    void PoleStop() asm("PlayerStateInit_ClimbPoleStop");
    void PoleFall() asm("PlayerStateInit_ClimbPoleFall");
    void JumpOffPole() asm("PlayerStateInit_JumpOffPole");
    void DropPoleFront() asm("PlayerClearClimbPoleTackOn");
    /* states: hurt */
    void HurtState() asm("PlayerStateInit_Hurt");
    void HurtStanding() asm("PlayerStateInit_HurtStanding");
    void KnockedLeft() asm("PlayerStateInit_HitKnockbackLeft");
    void KnockedRight() asm("PlayerStateInit_HitKnockbackRight");
    void KnockedUp() asm("PlayerStateInit_HurtKnockbackUp");
    void BlownUpRight() asm("PlayerStateInit_HurtKnockbackUpRight");
    void BlownDownRight() asm("PlayerStateInit_HurtKnockbackDownRight");
    void BlownDown() asm("PlayerStateInit_HurtKnockbackDown");
    void BlownDownLeft() asm("PlayerStateInit_HurtKnockbackDownLeft");
    void BlownUpLeft() asm("PlayerStateInit_HurtKnockbackUpLeft");
    void Die() asm("PlayerState_Death");
    void StartDying() asm("PlayerState_DeathStart");
    /* states: powerups */
    void PhoenixHand() asm("PlayerStateInit_PhoenixHand");
    void PhartHead() asm("PlayerStateInit_PhartHead");
    void PhartHeadDone() asm("PlayerState_PhartHeadComplete");
    void BackToBody() asm("Player_BackToBody");
    void UniverseEnema() asm("UniverseEnemaActivate");
    void KillAllEnemies() asm("UniverseEnemaKillAllEnemies");
    void ShowGlow() asm("SpawnUniverseEnemaGlow");
    void SuperWillie() asm("PlayerStateInit_SuperWillie");
    void SuperWillieLand() asm("PlayerStateInit_SuperWillieLand");
    void SuperWillieRecover() asm("PlayerStateInit_SuperWillieRecover");
    void SuperWillieDone() asm("PlayerState_SuperWillieComplete");
    /* states: into and out of the level */
    void EnterLevel() asm("PlayerStateInit_EnterLevel");
    void LeaveLevel() asm("PlayerState_LevelExitTeleporter");
    void ToExit() asm("PlayerState_TransitionToLevelExit");
    void ExitDone() asm("PlayerState_LevelExitComplete");
    void HideAndBounce() asm("PlayerState_HideAndClearBounce");
    void DebugCamera() asm("PlayerStateInit_DebugCamera");
    /* what a state calls when it ends */
    void ClearBounceFlag() asm("PlayerState_ClearBounceFlag");
    void StopBouncingAndShooting() asm("PlayerState_ClearBounceAndShooting");
    void StopShooting() asm("PlayerState_ClearShooting");
    void StopRunSound() asm("PlayerState_StopSoundAndClear");
    void StopPoleSound() asm("PlayerDestroyVoiceCallback");
    void LetGoOfPole() asm("PlayerState_RemoveAttachedEntity");
    void NormalHitbox() asm("PlayerCallback_RestoreNormalHitbox");
    void IdleHandlers() asm("PlayerCallback_SetIdleStateCallbacks");
    void HideGlow() asm("Player_HideGlow");
    /* the rest */
    void Setup(TickFn t, EventFn e, TickFn i, TickFn r, u32 image) asm("PlayerSetupCallbacksAndSprite");
    void Shrink() asm("PlayerEnterShrinkZone");
    void Unshrink() asm("PlayerExitShrinkZone");
    void ShowAttached(u32 sprite) asm("Player_ShowAttached");
    void ShowDust(u8 sound) asm("Player_ShowDust");
    void RandomTint() asm("Player_RandomTint");
    s16 GroundY(u8 tile, s16 px, s16 py) asm("Player_GroundY");
    u8 NearGround(u8 tile, s16 px, s16 py, s16 at) asm("Player_NearGround");
    s16 SnapY(s16 v) asm("TransformYCoordWithScaleSnapped");
    s16 SnapDownX(s16 v) asm("TransformXCoordWithScale");
    s16 SnapUpX(s16 v) asm("TransformXCoordWithScaleSnapped");
    s16 SnapDownY(s16 v) asm("TransformYCoordWithScale");
    s32 IsLethal(u8 *t) asm("CheckTileCollisionOverride");
    u8 CanMove(u8 left) asm("CheckWallCollision");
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
