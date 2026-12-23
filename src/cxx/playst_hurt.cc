/*
 * Losing the Halo, losing a life, and going back from the Phart Head to the body.
 *
 * @const PlayerState_ClearBounceFlag D_800A5F14
 * @const PlayerState_ClearBounceAndShooting D_800A5F1C
 * @const PlayerCallback_RestoreNormalHitbox D_800A5F5C
 * @const PlayerState_TransitionToLevelExit D_800A5F24
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
extern "C" {
void EntitySetCallback(Entity *e, TickFn f);
void SetAnimationFrameCallback(Entity *e, u32 key);
extern u16 runButton asm("D_800A5970");
void SetAnimationSpriteFlags(Entity *e, u32 id, u8 f);
void SetAnimationLoopFrame(Entity *e, u32 key);
void ClearEntityStateFlag(void *e);
void CleanupRespawnEntities(GameState *gs);
void RemoveEntityFromAllLists(GameState *gs, Entity *e);
void EntitySetRenderFlags(Entity *e, s32 flags);
void SetGameMode(u8 mode);
void SetCameraPositionDirect(GameState *gs, s16 x, s16 y);
}
struct HurtPlayer : Player {
    void Scale(s32 s) { scaleX = s; scaleY = s; baseScaleX = s; baseScaleY = s; }
    s32 OnHit(u16 ev, s32 arg, Entity *from) asm("PlayerCallback_CollisionHandlerWithQueue");
    s32 OnClipEnd(u16 ev, s32 arg, Entity *from) asm("PlayerEvent_ZoneTriggerHandlerV2");
    void ToExit() asm("PlayerState_TransitionToLevelExit");
    void Exit() asm("PlayerState_LevelExitComplete");
    void WaitTick() asm("PlayerState_QueuedCallbackTimer");
    void WakeUp() asm("PlayerStateInit_WakeUp");
    void LeavePlatform() {
        if (plat) {
            s16 speed = velY;
            if (scaleX == 0x8000) speed = speed >> 1;
            plat->Send(EV_RIDER_OFF, speed, this);
            plat = 0;
        }
    }
    void SetTint(u8 r, u8 g, u8 b) {
        rgb[0] = r;
        rgb[1] = g;
        rgb[2] = b;
        ctx->SetColour(rgb[0], rgb[1], rgb[2]);
    }
    void JumpInput() asm("PlayerCallback_JumpTickHandler");
    void Jump() asm("PlayerStateInit_BounceJumpAnimation");
    void ButtBounce() asm("PlayerStateInit_ButtBounce");
    void JumpOffPole() asm("PlayerStateInit_JumpOffPole");
    void StopShooting() asm("PlayerState_ClearBounceAndShooting");
    void LandFromRide() asm("PlayerState_LandingFromRide");
    void ShootJumping() asm("PlayerStateInit_ContinueShootJumping");
    void StartFall() asm("PlayerStateInit_Fall");
    void SetTopSpeed() { if (pInput->held & runButton) maxVel = 0x38000; else maxVel = 0x28000; }
    void LeavePlatformUnscaled() {
        if (plat) {
            s16 speed = velY;
            /* No code comes from these two: speed is 0 on the only path here. */
            if (flipX) speed = speed >> 1;
            if (PlainScaleX() == 0x8000) speed = speed >> 1;
            plat->Send(EV_RIDER_OFF, speed, this);
            plat = 0;
        }
    }
    void ChuteOpen() asm("PlayerStateInit_ChuteOpen");
    void ChuteFloat() asm("PlayerStateInit_ChuteFloat");
    void NormalHitbox() asm("PlayerCallback_RestoreNormalHitbox");
    void Elevator() asm("PlayerStateInit_Elevator");
    void OnElevator() asm("PlayerCallback_ElevatorPhysics");
    void DebugCamera() asm("PlayerStateInit_DebugCamera");
    void DebugTick() asm("PlayerState_DebugCameraTick");
    void DebugInput() asm("PlayerCallback_DebugCameraInput");
    void Hurt() asm("PlayerStateInit_Hurt");
    void BackToBody() asm("PlayerStateInit_ReturnToPhartHeadBody");
};
void HurtPlayer::Hurt() {
    invuln = 0x78;
    carryX = 0;
    g_pGameState->bouncing = 1;
    maxVel = 0x28000;
    velX = 0;
    cushion = 0;
    timer13C = 0;
    LeavePlatform();
    if (g_pPlayerState->powerups & 1) {
        g_pPlayerState->powerups &= ~1;
        SetHandlers((TickFn)&Player::PlayerState_CooldownTick, (EventFn)&HurtPlayer::OnHit, (TickFn)&Player::PlayerCallback_JumpInputAndCounters, (TickFn)&Player::PlayerCallback_FallingPhysicsMain);
        SetEntitySpriteId(this, SPR_KLAY_HURT_NORMAL, 1);
        SetQueued((TickFn)&Player::PlayerStateInit_BounceActive);
        EntitySetCallback(this, (TickFn)&Player::ClearBounceFlag);
    } else {
        dying = 1;
        SetHandlers((TickFn)&Player::PlayerState_CooldownTick, (EventFn)&HurtPlayer::OnClipEnd, 0, (TickFn)&Player::PlayerCallback_FallingPhysicsMain);
        SetEntitySpriteId(this, SPR_KLAY_HURT_NORMAL, 1);
        EntitySetCallback(this, (TickFn)&HurtPlayer::ToExit);
        SetQueued((TickFn)&HurtPlayer::Exit);
    }
}
void HurtPlayer::BackToBody() {
    CleanupRespawnEntities(g_pGameState);
    RemoveEntityFromAllLists(g_pGameState, headBody);
    x = headPos.x;
    y = headPos.y;
    invuln = 0x78;
    headBody = 0;
    if (!keepTint) {
        savedR = headR;
        savedG = headG;
        savedB = headB;
    }
    g_pPlayerState->small = headSmall;
    if (g_pPlayerState->small) Scale(0x8000);
    else Scale(g_pGameState->worldScale);
    SetGameMode(gameMode = headMode);
    SetSpawnOffsetGroup1(g_pGameState, (u8)headLeadX);
    SetSpawnOffsetGroup2(g_pGameState, (u8)headLeadY);
    leadX = headLeadX;
    leadY = headLeadY;
    SetCameraPositionDirect(g_pGameState, 0, 0);
    ctx->ghost = 0;
    SetTint(savedR, savedG, savedB);
    phartHeadTimer = 0;
    LeavePlatform();
    velY = 0;
    carryX = 0;
    wakeTimer = 60;
    SetHandlers((TickFn)&HurtPlayer::WaitTick, (EventFn)&Player::OnZoneTrigger, 0, 0);
    SetEntitySpriteId(this, SPR_KLAY_PU_FARTHEAD, 1);
    SetAnimationFrameIndex(this, -1);
    EntitySetRenderFlags(this, 0);
    SetQueued((TickFn)&HurtPlayer::WakeUp);
}
void HurtPlayer::ButtBounce() {
    LeavePlatform();
    g_pGameState->bouncing = 1;
    bounces %= 3;
    u32 image;
    if (bounces == 0) image = SPR_KLAY_BUTT_BOUNCE;
    else if (bounces == 1) image = SPR_KLAY_BUTT_BOUNCE_2;
    else image = SPR_KLAY_BUTT_BOUNCE_3;
    if (timer13C) {
        if (bounces == 2) landingTimer = 10;
        else landingTimer = 5;
        jumpBuf = 0;
    } else {
        landingTimer = 0;
        jumpBuf = 5;
    }
    cushion = -0x1200;
    bounceLock = 0;
    jumpHold = 0;
    altSpeed = 0;
    velX = 0;
    velY = -0x60000;
    timer13C = 0;
    SetHandlers((TickFn)&Player::PlayerState_CooldownTick, (EventFn)&HurtPlayer::OnHit, (TickFn)&HurtPlayer::JumpInput, (TickFn)&Player::PlayerCallback_FallingPhysicsMain);
    SetEntitySpriteId(this, image, 1);
    SetQueued((TickFn)&HurtPlayer::Jump);
    EntitySetCallback(this, (TickFn)&Player::ClearBounceFlag);
}
void HurtPlayer::JumpOffPole() {
    g_pGameState->lookBehind = 0;
    if (poleFront) {
        RemoveEntityFromAllLists(g_pGameState, poleFront);
        poleFront = 0;
    }
    g_pGameState->bouncing = 1;
    landingTimer = 10;
    bounceLock = 3;
    maxVel = 0x28000;
    velX = 0;
    jumpHold = 0;
    altSpeed = 0;
    cushion = -0x4C00;
    velY = -0x24000;
    timer13C = 0;
    SetHandlers((TickFn)&Player::PlayerState_CooldownTick, (EventFn)&HurtPlayer::OnHit, (TickFn)&Player::PlayerCallback_JumpInputAndCounters, (TickFn)&Player::PlayerCallback_FallingPhysicsMain);
    SetEntitySpriteId(this, SPR_KLAY_JUMP_NORMAL, 1);
    SetAnimationFrameCallback(this, 0x1A800898);
    SetQueued((TickFn)&Player::PlayerStateInit_BounceActive);
    EntitySetCallback(this, (TickFn)&Player::ClearBounceFlag);
    LeavePlatform();
}
void HurtPlayer::LandFromRide() {
    g_pGameState->bouncing = 1;
    SetTopSpeed();
    landingTimer = 5;
    cushion = -0x1200;
    velX = 0;
    bounceLock = 0;
    jumpHold = 0;
    altSpeed = 0;
    velY = -0x60000;
    LeavePlatformUnscaled();
    timer13C = 0;
    SetHandlers((TickFn)&Player::PlayerState_CooldownTick, (EventFn)&HurtPlayer::OnHit, (TickFn)&Player::PlayerCallback_JumpInputAndCounters, (TickFn)&Player::PlayerCallback_FallingPhysicsMain);
    SetEntitySpriteId(this, SPR_KLAY_JUMP_NORMAL, 1);
    SetAnimationFrameIndex(this, 1);
    SetQueued((TickFn)&Player::PlayerStateInit_BounceActive);
    EntitySetCallback(this, (TickFn)&Player::ClearBounceFlag);
}
void HurtPlayer::ShootJumping() {
    g_pGameState->bouncing = 1;
    shotY = -0x27;
    SetTopSpeed();
    velY += -0x60000;
    landingTimer = 5;
    cushion = -0x1200;
    velX = 0;
    bounceLock = 0;
    jumpHold = 0;
    altSpeed = 0;
    timer13C = 0;
    if (velY < -0x90000) velY = -0x90000;
    SetTick((TickFn)&Player::PlayerState_CooldownTick);
    SetEvent((EventFn)&Player::PlayerCallback_ShootJumpingEventHandler);
    SetInput((TickFn)&Player::PlayerCallback_JumpInputAndCounters);
    isShooting = 1;
    SetRender((TickFn)&Player::PlayerCallback_FallingPhysicsMain);
    SetAnimationSpriteFlags(this, SPR_KLAY_SHOOT_JUMPING, 1);
    SetQueued((TickFn)&Player::PlayerStateInit_BounceActive);
    EntitySetCallback(this, (TickFn)&HurtPlayer::StopShooting);
    LeavePlatform();
}
void HurtPlayer::StartFall() {
    SetTopSpeed();
    landingTimer = 0;
    bounceLock = 0;
    jumpHold = 0;
    altSpeed = 0;
    cushion = 0;
    velX = 0;
    timer13C = 0;
    if (velY < -0x90000) velY = -0x90000;
    SetHandlers((TickFn)&Player::PlayerState_CooldownTick, (EventFn)&Player::PlayerEntityCollisionHandler, (TickFn)&Player::PlayerCallback_JumpInputAndCounters, (TickFn)&Player::PlayerCallback_FallingPhysicsMain);
    SetEntitySpriteId(this, SPR_KLAY_FALL, 1);
    SetAnimationLoopFrame(this, 0x1084280);
    SetAnimationFrameIndex(this, 0);
    LeavePlatform();
}
void HurtPlayer::ChuteOpen() {
    LeavePlatform();
    ClearEntityStateFlag(bird);
    drifting = 1;
    g_pGameState->bouncing = 0;
    g_pGameState->look.x = 0x28;
    g_pGameState->look.y = -0x10;
    SetHandlers((TickFn)&Player::PlayerState_CooldownTick, (EventFn)&HurtPlayer::OnHit, (TickFn)&Player::PlayerCallback_JumpInputAndCounters, (TickFn)&Player::PlayerCallback_FallingPhysicsMain);
    SetEntitySpriteId(this, SPR_KLAY_FLIGHTY_CHUTE_OPEN, 1);
    SetQueued((TickFn)&HurtPlayer::ChuteFloat);
    EntitySetCallback(this, (TickFn)&HurtPlayer::NormalHitbox);
}
void HurtPlayer::Elevator() {
    PlayEntityPositionSound(this, FX_OBJECT_ELEVATOR);
    velY = 0;
    carryX = 0;
    SetHandlers((TickFn)&Player::PlayerTickCallback, (EventFn)&Player::PlayerEntityCollisionHandler, 0, (TickFn)&HurtPlayer::OnElevator);
    SetEntitySpriteId(this, SPR_KLAY_FALL, 1);
    SetAnimationLoopFrame(this, 0x1084280);
    SetAnimationFrameIndex(this, 0);
    LeavePlatform();
}
void HurtPlayer::DebugCamera() {
    if (poleFront) {
        RemoveEntityFromAllLists(g_pGameState, poleFront);
        poleFront = 0;
    }
    SetHandlers((TickFn)&HurtPlayer::DebugTick, 0, (TickFn)&HurtPlayer::DebugInput, 0);
    SetEntitySpriteId(this, SPR_OBJECT_CURLY_BONUS_EXIT, 1);
    LeavePlatform();
}
