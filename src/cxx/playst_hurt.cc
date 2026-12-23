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
void ClearEntityStateFlag(void *e);
void CleanupRespawnEntities(GameState *gs);
void SetGameMode(u8 mode);
}
void Player::HurtState() {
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
        SetHandlers((TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEventClip, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
        SetSprite(SPR_KLAY_HURT_NORMAL, 1);
        SetQueued((TickFn)&Player::Bounce);
        SetOnExit((TickFn)&Player::ClearBounceFlag);
    } else {
        dying = 1;
        SetHandlers((TickFn)&Player::CooldownTick, (EventFn)&Player::OnClipEnd, 0, (TickFn)&Player::AirMove);
        SetSprite(SPR_KLAY_HURT_NORMAL, 1);
        SetOnExit((TickFn)&Player::ToExit);
        SetQueued((TickFn)&Player::ExitDone);
    }
}
void Player::BackToBody() {
    CleanupRespawnEntities(g_pGameState);
    g_pGameState->Remove(headBody);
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
    if (g_pPlayerState->small) SetAllScales(0x8000);
    else SetAllScales(g_pGameState->worldScale);
    SetGameMode(gameMode = headMode);
    g_pGameState->SetLeadX((u8)headLeadX);
    g_pGameState->SetLeadY((u8)headLeadY);
    leadX = headLeadX;
    leadY = headLeadY;
    g_pGameState->PlaceCamera(0, 0);
    ctx->ghost = 0;
    SetTint(savedR, savedG, savedB);
    phartHeadTimer = 0;
    LeavePlatform();
    velY = 0;
    carryX = 0;
    wakeTimer = 60;
    SetHandlers((TickFn)&Player::WaitTick, (EventFn)&Player::OnZoneTrigger, 0, 0);
    SetSprite(SPR_KLAY_PU_FARTHEAD, 1);
    SetFrame(-1);
    SetLoops(0);
    SetQueued((TickFn)&Player::WakeUp);
}
void Player::ButtBounce() {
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
    SetHandlers((TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEventClip, (TickFn)&Player::JumpInput, (TickFn)&Player::AirMove);
    SetSprite(image, 1);
    SetQueued((TickFn)&Player::BounceJump);
    SetOnExit((TickFn)&Player::ClearBounceFlag);
}
void Player::JumpOffPole() {
    g_pGameState->lookBehind = 0;
    if (poleFront) {
        g_pGameState->Remove(poleFront);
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
    SetHandlers((TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEventClip, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_JUMP_NORMAL, 1);
    SetFrameByCue(0x1A800898);
    SetQueued((TickFn)&Player::Bounce);
    SetOnExit((TickFn)&Player::ClearBounceFlag);
    LeavePlatform();
}
void Player::LandFromRide() {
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
    SetHandlers((TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEventClip, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_JUMP_NORMAL, 1);
    SetFrame(1);
    SetQueued((TickFn)&Player::Bounce);
    SetOnExit((TickFn)&Player::ClearBounceFlag);
}
void Player::ContinueShootJumping() {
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
    SetTick((TickFn)&Player::CooldownTick);
    SetEvent((EventFn)&Player::OnShootJumping);
    SetInput((TickFn)&Player::AirInput);
    isShooting = 1;
    SetRender((TickFn)&Player::AirMove);
    SwapSprite(SPR_KLAY_SHOOT_JUMPING, 1);
    SetQueued((TickFn)&Player::Bounce);
    SetOnExit((TickFn)&Player::StopBouncingAndShooting);
    LeavePlatform();
}
void Player::Fall() {
    SetTopSpeed();
    landingTimer = 0;
    bounceLock = 0;
    jumpHold = 0;
    altSpeed = 0;
    cushion = 0;
    velX = 0;
    timer13C = 0;
    if (velY < -0x90000) velY = -0x90000;
    SetHandlers((TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEvent, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_FALL, 1);
    SetLoopByCue(0x1084280);
    SetFrame(0);
    LeavePlatform();
}
void Player::ChuteOpen() {
    LeavePlatform();
    ClearEntityStateFlag(bird);
    drifting = 1;
    g_pGameState->bouncing = 0;
    g_pGameState->look.x = 0x28;
    g_pGameState->look.y = -0x10;
    SetHandlers((TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEventClip, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_FLIGHTY_CHUTE_OPEN, 1);
    SetQueued((TickFn)&Player::ChuteFloat);
    SetOnExit((TickFn)&Player::NormalHitbox);
}
void Player::Elevator() {
    Play(FX_OBJECT_ELEVATOR);
    velY = 0;
    carryX = 0;
    SetHandlers((TickFn)&Player::Tick, (EventFn)&Player::OnAirEvent, 0, (TickFn)&Player::ElevatorMove);
    SetSprite(SPR_KLAY_FALL, 1);
    SetLoopByCue(0x1084280);
    SetFrame(0);
    LeavePlatform();
}
void Player::DebugCamera() {
    if (poleFront) {
        g_pGameState->Remove(poleFront);
        poleFront = 0;
    }
    SetHandlers((TickFn)&Player::DebugTick, 0, (TickFn)&Player::DebugInput, 0);
    SetSprite(SPR_OBJECT_CURLY_BONUS_EXIT, 1);
    LeavePlatform();
}
