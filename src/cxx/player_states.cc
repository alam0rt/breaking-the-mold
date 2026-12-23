/*
 * Player states: each one sets the four handlers, a sprite, and what comes
 * after it.
 *
 * @switch PlayerProcessBounceCollision D_80011844
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 * @symbol __6TackOnP6Player InitClimbPoleTackOnEntity
 * @const PlayerState_ClearShooting D_800A5F04
 * @const PlayerState_ClearBounceFlag D_800A5F14
 * @const PlayerState_PhartHeadComplete D_800A5F44
 * @const UniverseEnemaKillAllEnemies D_800A5F4C
 * @const PlayerCallback_RestoreNormalHitbox D_800A5F5C
 * @const PlayerStateInit_JumpOffPole D_800A5EA8
 * @const PlayerStateInit_ClimbPoleStop D_800A5EC0
 * @const PlayerStateInit_HurtKnockbackDownRight D_800A5D38
 * @const PlayerStateInit_HurtKnockbackDown D_800A5D40
 * @const PlayerStateInit_HurtKnockbackDownLeft D_800A5D48
 * @const PlayerStateInit_HitKnockbackRight D_800A5D50
 * @const PlayerStateInit_HitKnockbackLeft D_800A5D58
 * @const PlayerStateInit_HurtKnockbackUpRight D_800A5D60
 * @const PlayerStateInit_HurtKnockbackUp D_800A5D68
 * @const PlayerStateInit_HurtKnockbackUpLeft D_800A5D70
 * @const PlayerStateInit_ReturnToPhartHeadBody D_800A5D78
 * @const PlayerState_Death D_800A5D80
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
extern "C" {
u32 GetLevelFlags(void *level);
void SetAnimationSpriteFlags(Entity *e, u32 id, u8 f);
void SetAnimationLoopFrame(Entity *e, u32 key);
void SetAnimationSpriteCallback(Entity *e, u32 key);
void SetAnimationFrameCallback(Entity *e, u32 key);
void ClearEntityStateFlag(void *e);
void PlayerFireProjectile(Player *p);
void SendMessageToPlayerVariant(GameState *gs, s32 mask, s32 ev, s32 arg, Entity *from);
extern Point D_8009C2E0[];
}
struct TackOn : Entity { s32 p100; TackOn(Player *p); };
static inline u8 Wall(u8 tile) { return tile == 0x65; }
struct StatePlayer : Player {
    /* states */
    void DownRight() asm("PlayerStateInit_HurtKnockbackDownRight");
    void Down() asm("PlayerStateInit_HurtKnockbackDown");
    void DownLeft() asm("PlayerStateInit_HurtKnockbackDownLeft");
    void Right() asm("PlayerStateInit_HitKnockbackRight");
    void Left() asm("PlayerStateInit_HitKnockbackLeft");
    void UpRight() asm("PlayerStateInit_HurtKnockbackUpRight");
    void Up() asm("PlayerStateInit_HurtKnockbackUp");
    void UpLeft() asm("PlayerStateInit_HurtKnockbackUpLeft");
    void BackToBody() asm("PlayerStateInit_ReturnToPhartHeadBody");
    void Die() asm("PlayerState_Death");
    void Stunned() asm("PlayerStateInit_TripStunned");
    void PoleIdle() asm("PlayerStateInit_ClimbPoleIdle");
    void PoleStop() asm("PlayerStateInit_ClimbPoleStop");
    void PoleLand() asm("PlayerStateInit_ClimbPoleLand");
    void JumpOffPole() asm("PlayerStateInit_JumpOffPole");
    void EnterLevel() asm("PlayerStateInit_EnterLevel");
    void PhartHead() asm("PlayerStateInit_PhartHead");
    void ChuteTurn() asm("PlayerStateInit_ChuteTurn");
    void ChuteFloat() asm("PlayerStateInit_ChuteFloat");
    void ChuteClose() asm("PlayerStateInit_ChuteClose");
    void Willie() asm("PlayerStateInit_SuperWillie");
    void WillieLand() asm("PlayerStateInit_SuperWillieLand");
    void Enema() asm("UniverseEnemaActivate");
    void WakeUp() asm("PlayerStateInit_WakeUp");
    void RunStop() asm("PlayerStateInit_RunStopUnused");
    void HurtStanding() asm("PlayerStateInit_HurtStanding");
    void Bounce() asm("PlayerStateInit_BounceActive");
    void ShootStanding() asm("PlayerStateInit_ContinueShootStandingFromDuck");
    void ShootDucking() asm("PlayerStateInit_ContinueShootDucking");
    void DuckIdle() asm("PlayerStateInit_DuckIdle");
    void IdleHandlers() asm("PlayerCallback_SetIdleStateCallbacks");
    /* what they call when done */
    void StopShooting() asm("PlayerState_ClearShooting");
    void HeadDone() asm("PlayerState_PhartHeadComplete");
    void KillAll() asm("UniverseEnemaKillAllEnemies");
    void NormalHitbox() asm("PlayerCallback_RestoreNormalHitbox");
    /* handlers */
    void IdleTick() asm("PlayerState_IdleRandom");
    void PoleInput() asm("PlayerCallback_ClimbPoleInputHandler");
    void PoleMoveInput() asm("PlayerCallback_ClimbPoleMoveInputHandler");
    void PoleMove() asm("PlayerCallback_ClimbPolePhysics");
    void DuckInput() asm("PlayerCallback_DuckInputHandler");
    void Ground() asm("PlayerCallback_VerticalCollisionCheck");
    void Follow() asm("PlayerCallback_PlatformFollowUpdate");
    void Walls() asm("PlayerCallback_HorizontalWallCollision");
    void Ride() asm("PlayerCallback_RidingPlatformPhysics");
    void Draw() asm("ApplyEntityPositionUpdate");
    s32 OnHit(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_CollisionHandlerWithQueue");
    s32 OnIdle(u16 ev, s32 arg, Entity *from) asm("PlayerEntityEventHandler");
    s32 OnPole(u16 ev, s32 arg, Entity *from) asm("PlayerEntityEventHandlerAlt");
    s32 OnPoleQueue(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_EventHandlerAltWithQueue");
    s32 OnEnema(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_UniverseEnemaEventHandler");
    s32 OnHead(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_PhartHeadEventHandler");
    s32 OnChuteClose(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_ChuteCloseEventHandler");
    s32 OnWillie(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_SuperWillieEventHandler");
    s32 OnClipEnd(u16 ev, s32 arg, Entity *from) asm("PlayerEvent_ZoneTriggerHandlerV2");
    s32 OnShoot(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_ShootEventHandler");
    s32 OnShootJumping(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_ShootJumpingEventHandler");
    s32 OnDead(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_DeathDebrisSpawner");
    void HitTile(u8 tile) asm("PlayerProcessBounceCollision");
    u8 Harmless(u8 *tile) asm("CheckTileCollisionOverride");
    void ShowGlow() asm("SpawnUniverseEnemaGlow");
    void StopMoving() {
        maxVel = 0x28000;
        landingTimer = 0;
        bounceLock = 0;
        jumpHold = 0;
        altSpeed = 0;
        velX = 0;
        cushion = 0;
        timer13C = 0;
        carryX = 0;
        velY = 0;
    }
};
void StatePlayer::HitTile(u8 tile) {
    if (tile == 0xDE && (u16)GetLevelFlags(g_pGameState->level) >> 15) {
        Point pos;
        pos.x = x;
        pos.y = y;
        AddEntityToSortedRenderList(g_pGameState, new Particle(SPR_FX_SPLASH, pos, flipX, scaleX, 0x3E9, 0));
    }
    if (g_pPlayerState->powerups & 1) {
        switch (tile) {
        case 0xB5: EntitySetState(this, (TickFn)&StatePlayer::DownRight); break;
        case 0xB6: EntitySetState(this, (TickFn)&StatePlayer::Down); break;
        case 0xB7: EntitySetState(this, (TickFn)&StatePlayer::DownLeft); break;
        case 0xC9: EntitySetState(this, (TickFn)&StatePlayer::Right); break;
        case 0xCB: EntitySetState(this, (TickFn)&StatePlayer::Left); break;
        case 0xDD: EntitySetState(this, (TickFn)&StatePlayer::UpRight); break;
        case 0xDE: EntitySetState(this, (TickFn)&StatePlayer::Up); break;
        case 0xDF: EntitySetState(this, (TickFn)&StatePlayer::UpLeft); break;
        }
    } else if (phartHeadTimer) {
        EntitySetState(this, (TickFn)&StatePlayer::BackToBody);
    } else {
        EntitySetState(this, (TickFn)&StatePlayer::Die);
    }
}
s32 StatePlayer::OnShootJumping(u16 ev, s32 arg, Entity *from) {
    s32 result = PlayerBounceCallback(ev, arg, from);
    switch (ev) {
    case EV_ANIM_CUE:
        switch ((u32)arg) {
        case 0x2809A510:
            PlayerFireProjectile(this);
            break;
        case 0x382C92C1: {
            Point pos;
            pos.x = x + 0x14;
            if (flipX) pos.x = x - 0x14;
            pos.y = y + shotY;
            AddEntityToSortedRenderList(g_pGameState, new Particle(SPR_FX_SHOOT_NORMAL, pos, flipX, scaleX, 0x3D4, 0));
            break;
        }
        case 0x221017CA:
            if (shotQueued) {
                SetAnimationFrameCallback(this, 0x2809A510);
                shotQueued = 0;
            } else {
                isShooting = 0;
                SetInput((TickFn)&Player::PlayerCallback_JumpInputAndCounters);
            }
            break;
        }
        break;
    }
    return result;
}
void StatePlayer::Enema() {
    SendMessageToPlayerVariant(g_pGameState, 0x40, EV_ENEMA, 0, this);
    g_pGameState->freezeWorld = 1;
    carryX = 0;
    glowStep = 0;
    trailStep = 0;
    blastStep = 0;
    SetHandlers((TickFn)&Player::PlayerTickCallback, (EventFn)&StatePlayer::OnEnema, 0, (TickFn)(plat ? &StatePlayer::Follow : &StatePlayer::Ground));
    SetEntitySpriteId(this, SPR_KLAY_PU_UNIVERSE_ENEMA, 1);
    EntitySetCallback(this, (TickFn)&StatePlayer::KillAll);
    SetQueued((TickFn)&StatePlayer::Stunned);
}
void StatePlayer::PoleStop() {
    if (spriteId == SPR_KLAY_CLIMB_POLE_DOWN) {
        SetHandlers((TickFn)&Player::PlayerTickCallback, (EventFn)&StatePlayer::OnPole, (TickFn)&StatePlayer::PoleInput, 0);
        SetEntitySpriteId(this, SPR_KLAY_CLIMB_POLE_IDLE, 1);
    } else {
        SetRender(0);
        SetEvent((EventFn)&StatePlayer::OnPoleQueue);
        SetInput((TickFn)&StatePlayer::PoleInput);
        SetQueued((TickFn)&StatePlayer::PoleIdle);
    }
}
void StatePlayer::EnterLevel() {
    StopMoving();
    ctx->visible = 1;
    g_pGameState->bouncing = 1;
    SetHandlers((TickFn)&Player::PlayerState_CooldownTick, (EventFn)&StatePlayer::OnHit, (TickFn)&Player::PlayerCallback_JumpInputAndCounters, (TickFn)&Player::PlayerCallback_FallingPhysicsMain);
    SetEntitySpriteId(this, SPR_KLAY_ENTER_LEVEL, 1);
    SetQueued((TickFn)&StatePlayer::Bounce);
    EntitySetCallback(this, (TickFn)&Player::ClearBounceFlag);
}
void StatePlayer::PoleMoveInput() {
    u8 moved = 0;
    u16 keys = pInput->pressed;
    if (keys & 4) moved = 1;
    else if (keys & 1) moved = 1;
    else if (keys & 8) moved = 1;
    else if (keys & 2) moved = 1;
    if (moved) PlayEntityPositionSound(this, FX_BUTTON_BUZZER);
    if (pInput->pressed & jumpButton) {
        u8 tile = EntityApplyMovementCallbacks(this, x, y - 0x40);
        Harmless(&tile);
        if (!Wall(tile)) {
            if (pInput->held & 0x8000) SetEntityFacingDirection(this, 1);
            else if (pInput->held & 0x2000) SetEntityFacingDirection(this, 0);
            EntitySetState(this, (TickFn)&StatePlayer::JumpOffPole);
        }
    } else if (!(pInput->held & 0x5000)) {
        EntitySetState(this, (TickFn)&StatePlayer::PoleStop);
    } else if (pInput->pressed & 0x8000) {
        g_pGameState->lookBehind = !flipX;
    } else if (pInput->pressed & 0x2000) {
        g_pGameState->lookBehind = flipX;
    }
}
void StatePlayer::PhartHead() {
    g_pGameState->freezeWorld = 1;
    StopMoving();
    carryX = 0;
    SetHandlers((TickFn)&Player::PlayerTickCallback, (EventFn)&StatePlayer::OnHead, 0, (TickFn)&StatePlayer::Draw);
    SetEntitySpriteId(this, SPR_KLAY_PU_FARTHEAD, 1);
    EntitySetCallback(this, (TickFn)&StatePlayer::HeadDone);
    SetQueued((TickFn)&StatePlayer::Bounce);
}
void StatePlayer::ChuteTurn() {
    ClearEntityStateFlag(bird);
    drifting = 1;
    g_pGameState->bouncing = 0;
    g_pGameState->look.x = 0x28;
    g_pGameState->look.y = -0x10;
    SetHandlers((TickFn)&Player::PlayerState_CooldownTick, (EventFn)&StatePlayer::OnHit, (TickFn)&Player::PlayerCallback_JumpInputAndCounters, (TickFn)&Player::PlayerCallback_FallingPhysicsMain);
    SetEntitySpriteId(this, SPR_KLAY_FLIGHTY_TURN, 1);
    SetQueued((TickFn)&StatePlayer::ChuteFloat);
    EntitySetCallback(this, (TickFn)&StatePlayer::NormalHitbox);
}
void StatePlayer::ChuteClose() {
    ClearEntityStateFlag(bird);
    drifting = 0;
    g_pGameState->bouncing = 1;
    g_pGameState->look.x = 0x28;
    g_pGameState->look.y = -0x30;
    SetHandlers((TickFn)&Player::PlayerState_CooldownTick, (EventFn)&StatePlayer::OnChuteClose, (TickFn)&Player::PlayerCallback_JumpInputAndCounters, (TickFn)&Player::PlayerCallback_FallingPhysicsMain);
    SetEntitySpriteId(this, SPR_KLAY_FLIGHTY_CHUTE_CLOSE, 1);
    SetQueued((TickFn)&StatePlayer::Bounce);
    EntitySetCallback(this, (TickFn)&StatePlayer::NormalHitbox);
}
void StatePlayer::PoleLand() {
    if (!poleFront) {
        poleFront = new TackOn(this);
        AddEntityToSortedRenderList(g_pGameState, poleFront);
    }
    SetHandlers((TickFn)&Player::PlayerTickCallback, (EventFn)&StatePlayer::OnPoleQueue, (TickFn)&StatePlayer::PoleInput, (TickFn)&StatePlayer::PoleMove);
    SetEntitySpriteId(this, SPR_KLAY_CLIMB_POLE_LAND, 1);
    SetQueued((TickFn)&StatePlayer::PoleIdle);
}
void StatePlayer::Willie() {
    g_pGameState->freezeWorld = 1;
    carryX = 0;
    SetHandlers((TickFn)&Player::PlayerTickCallback, (EventFn)&StatePlayer::OnWillie, 0, (TickFn)(plat ? &StatePlayer::Follow : &StatePlayer::Ground));
    SetEntitySpriteId(this, SPR_KLAY_PU_SUPERWILLIE, 1);
    SetQueued((TickFn)&StatePlayer::WillieLand);
}
void StatePlayer::WakeUp() {
    velY = 0;
    carryX = 0;
    SetHandlers((TickFn)&Player::PlayerTickCallback, (EventFn)&StatePlayer::OnClipEnd, (TickFn)&Player::PlayerCallback_IdleInputHandler, (TickFn)(plat ? &StatePlayer::Ride : &StatePlayer::Walls));
    SetEntitySpriteId(this, SPR_KLAY_WAKE_UP, 1);
    SetQueued((TickFn)&Player::PlayerStateInit_Idle);
}
void StatePlayer::RunStop() {
    carryX = 0;
    SetHandlers((TickFn)&Player::PlayerTickCallback, (EventFn)&Player::PlayerCallback_EventHandlerWithQueue, (TickFn)&Player::PlayerCallback_IdleInputHandler, (TickFn)(plat ? &StatePlayer::Ride : &StatePlayer::Walls));
    SetEntitySpriteId(this, SPR_KLAY_RUN_STOP, 1);
    SetQueued((TickFn)&Player::PlayerStateInit_Idle);
}
void StatePlayer::HurtStanding() {
    carryX = 0;
    invuln = 0x78;
    SetHandlers((TickFn)&Player::PlayerTickCallback, (EventFn)&Player::PlayerCallback_EventHandlerWithQueue, 0, (TickFn)(plat ? &StatePlayer::Ride : &StatePlayer::Walls));
    SetEntitySpriteId(this, SPR_KLAY_HURT_NORMAL, 1);
    SetQueued((TickFn)&Player::PlayerStateInit_Idle);
}
void StatePlayer::Die() {
    g_pGameState->canPause = 0;
    dying = 1;
    ctx->SetBlend(1);
    SetHandlers((TickFn)&Player::PlayerTickCallback, (EventFn)&StatePlayer::OnDead, 0, (TickFn)&StatePlayer::Draw);
    SetEntitySpriteId(this, SPR_KLAY_DIE_EXPLODE, 1);
    invuln = 0;
    deathLoops = 1;
}
void StatePlayer::Bounce() {
    g_pGameState->bouncing = 1;
    SetHandlers((TickFn)&Player::PlayerState_CooldownTick, (EventFn)&Player::PlayerEntityCollisionHandler, (TickFn)&Player::PlayerCallback_JumpInputAndCounters, (TickFn)&Player::PlayerCallback_FallingPhysicsMain);
    SetEntitySpriteId(this, SPR_KLAY_JUMP_NORMAL, 1);
    EntitySetRenderFlags(this, 1);
    SetAnimationLoopFrame(this, 0x01084280);
    SetAnimationSpriteCallback(this, 0x02421405);
    EntitySetCallback(this, (TickFn)&Player::ClearBounceFlag);
}
void StatePlayer::ShootStanding() {
    shotY = -0x28;
    isShooting = 1;
    carryX = 0;
    velY = 0;
    SetTick((TickFn)&Player::PlayerTickCallback);
    SetEvent((EventFn)&StatePlayer::OnShoot);
    SetInput((TickFn)&Player::PlayerCallback_IdleInputHandler);
    if (plat) SetRender((TickFn)&StatePlayer::Ride);
    else SetRender((TickFn)&StatePlayer::Walls);
    SetAnimationSpriteFlags(this, SPR_KLAY_SHOOT_STANDING, 1);
    SetQueued((TickFn)&Player::PlayerStateInit_Idle);
    EntitySetCallback(this, (TickFn)&StatePlayer::StopShooting);
}
void StatePlayer::ShootDucking() {
    shotY = -0x17;
    isShooting = 1;
    SetTick((TickFn)&Player::PlayerTickCallback);
    SetEvent((EventFn)&StatePlayer::OnShoot);
    SetInput((TickFn)&StatePlayer::DuckInput);
    if (plat) SetRender((TickFn)&StatePlayer::Ride);
    else SetRender((TickFn)&StatePlayer::Walls);
    SetAnimationSpriteFlags(this, SPR_KLAY_SHOOT_DUCKING, 1);
    SetQueued((TickFn)&StatePlayer::DuckIdle);
    EntitySetCallback(this, (TickFn)&StatePlayer::StopShooting);
}
void StatePlayer::ShowGlow() {
    Point pos;
    pos.x = D_8009C2E0[glowStep].x;
    if (flipX) pos.x = -pos.x;
    pos.x += x;
    pos.y = y + D_8009C2E0[glowStep].y;
    Particle *glow = new Particle(SPR_FX_UNIVERSE_ENEMA_GLOW, pos, flipX, scaleX, 0x3D4, 0);
    glow->ctx->SetBlend(1);
    AddEntityToSortedRenderList(g_pGameState, glow);
    glowStep++;
}
void StatePlayer::IdleHandlers() {
    SetHandlers((TickFn)&StatePlayer::IdleTick, (EventFn)&StatePlayer::OnIdle, (TickFn)&Player::PlayerCallback_IdleInputHandler, (TickFn)(plat ? &StatePlayer::Ride : &StatePlayer::Walls));
    SetEntitySpriteId(this, SPR_KLAY_IDLE_NORMAL, 1);
}
