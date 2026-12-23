/*
 * Player states: each one sets the four handlers, a sprite, and what comes
 * after it.
 *
 * @switch PlayerProcessBounceCollision D_80011844
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 * @symbol __9PoleFrontP6Player       InitClimbPoleTackOnEntity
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
#include "player_parts.hh"
extern "C" {
void SendMessageToPlayerVariant(GameState *gs, s32 mask, s32 ev, s32 arg, Entity *from);
extern "C" Point D_8009C2E0[];
}
static inline u8 Wall(u8 tile) { return tile == 0x65; }
void Player::HitTile(u8 tile) {
    if (tile == 0xDE && g_pGameState->level.Splashes()) {
        Point pos;
        pos.x = x;
        pos.y = y;
        g_pGameState->Add(new Particle(SPR_FX_SPLASH, pos, flipX, scaleX, 0x3E9, 0));
    }
    if (g_pPlayerState->powerups & 1) {
        switch (tile) {
        case 0xB5: SetState((TickFn)&Player::BlownDownRight); break;
        case 0xB6: SetState((TickFn)&Player::BlownDown); break;
        case 0xB7: SetState((TickFn)&Player::BlownDownLeft); break;
        case 0xC9: SetState((TickFn)&Player::KnockedRight); break;
        case 0xCB: SetState((TickFn)&Player::KnockedLeft); break;
        case 0xDD: SetState((TickFn)&Player::BlownUpRight); break;
        case 0xDE: SetState((TickFn)&Player::KnockedUp); break;
        case 0xDF: SetState((TickFn)&Player::BlownUpLeft); break;
        }
    } else if (phartHeadTimer) {
        SetState((TickFn)&Player::BackToBody);
    } else {
        SetState((TickFn)&Player::Die);
    }
}
s32 Player::OnShootJumping(u16 ev, s32 arg, Entity *from) {
    s32 result = OnBounce(ev, arg, from);
    switch (ev) {
    case EV_ANIM_CUE:
        switch ((u32)arg) {
        case 0x2809A510:
            Shoot();
            break;
        case 0x382C92C1: {
            Point pos;
            pos.x = x + 0x14;
            if (flipX) pos.x = x - 0x14;
            pos.y = y + shotY;
            g_pGameState->Add(new Particle(SPR_FX_SHOOT_NORMAL, pos, flipX, scaleX, 0x3D4, 0));
            break;
        }
        case 0x221017CA:
            if (shotQueued) {
                SetFrameByCue(0x2809A510);
                shotQueued = 0;
            } else {
                isShooting = 0;
                SetInput((TickFn)&Player::AirInput);
            }
            break;
        }
        break;
    }
    return result;
}
void Player::UniverseEnema() {
    SendMessageToPlayerVariant(g_pGameState, 0x40, EV_ENEMA, 0, this);
    g_pGameState->freezeWorld = 1;
    carryX = 0;
    glowStep = 0;
    trailStep = 0;
    blastStep = 0;
    SetHandlers((TickFn)&Player::Tick, (EventFn)&Player::OnEnema, 0, (TickFn)(plat ? &Player::FollowPlatform : &Player::StickToGround));
    SetSprite(SPR_KLAY_PU_UNIVERSE_ENEMA, 1);
    SetOnExit((TickFn)&Player::KillAllEnemies);
    SetQueued((TickFn)&Player::Stunned);
}
void Player::PoleStop() {
    if (spriteId == SPR_KLAY_CLIMB_POLE_DOWN) {
        SetHandlers((TickFn)&Player::Tick, (EventFn)&Player::OnPoleEvent, (TickFn)&Player::PoleInput, 0);
        SetSprite(SPR_KLAY_CLIMB_POLE_IDLE, 1);
    } else {
        SetRender(0);
        SetEvent((EventFn)&Player::OnPoleEventClip);
        SetInput((TickFn)&Player::PoleInput);
        SetQueued((TickFn)&Player::PoleIdle);
    }
}
void Player::EnterLevel() {
    StopMoving();
    ctx->visible = 1;
    g_pGameState->bouncing = 1;
    SetHandlers((TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEventClip, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_ENTER_LEVEL, 1);
    SetQueued((TickFn)&Player::Bounce);
    SetOnExit((TickFn)&Player::ClearBounceFlag);
}
void Player::PoleMoveInput() {
    u8 moved = 0;
    u16 keys = pInput->pressed;
    if (keys & 4) moved = 1;
    else if (keys & 1) moved = 1;
    else if (keys & 8) moved = 1;
    else if (keys & 2) moved = 1;
    if (moved) Play(FX_BUTTON_BUZZER);
    if (pInput->pressed & jumpButton) {
        u8 tile = EntityApplyMovementCallbacks(this, x, y - 0x40);
        IsLethal(&tile);
        if (!Wall(tile)) {
            if (pInput->held & 0x8000) SetFlipX(1);
            else if (pInput->held & 0x2000) SetFlipX(0);
            SetState((TickFn)&Player::JumpOffPole);
        }
    } else if (!(pInput->held & 0x5000)) {
        SetState((TickFn)&Player::PoleStop);
    } else if (pInput->pressed & 0x8000) {
        g_pGameState->lookBehind = !flipX;
    } else if (pInput->pressed & 0x2000) {
        g_pGameState->lookBehind = flipX;
    }
}
void Player::PhartHead() {
    g_pGameState->freezeWorld = 1;
    StopMoving();
    carryX = 0;
    SetHandlers((TickFn)&Player::Tick, (EventFn)&Player::OnHead, 0, (TickFn)&Player::MoveByStep);
    SetSprite(SPR_KLAY_PU_FARTHEAD, 1);
    SetOnExit((TickFn)&Player::PhartHeadDone);
    SetQueued((TickFn)&Player::Bounce);
}
void Player::ChuteTurn() {
    bird->Leave();
    drifting = 1;
    g_pGameState->bouncing = 0;
    g_pGameState->look.x = 0x28;
    g_pGameState->look.y = -0x10;
    SetHandlers((TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEventClip, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_FLIGHTY_TURN, 1);
    SetQueued((TickFn)&Player::ChuteFloat);
    SetOnExit((TickFn)&Player::NormalHitbox);
}
void Player::ChuteClose() {
    bird->Leave();
    drifting = 0;
    g_pGameState->bouncing = 1;
    g_pGameState->look.x = 0x28;
    g_pGameState->look.y = -0x30;
    SetHandlers((TickFn)&Player::CooldownTick, (EventFn)&Player::OnChuteClose, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_FLIGHTY_CHUTE_CLOSE, 1);
    SetQueued((TickFn)&Player::Bounce);
    SetOnExit((TickFn)&Player::NormalHitbox);
}
void Player::GrabPole() {
    if (!poleFront) {
        poleFront = new PoleFront(this);
        g_pGameState->Add(poleFront);
    }
    SetHandlers((TickFn)&Player::Tick, (EventFn)&Player::OnPoleEventClip, (TickFn)&Player::PoleInput, (TickFn)&Player::PoleMove);
    SetSprite(SPR_KLAY_CLIMB_POLE_LAND, 1);
    SetQueued((TickFn)&Player::PoleIdle);
}
void Player::SuperWillie() {
    g_pGameState->freezeWorld = 1;
    carryX = 0;
    SetHandlers((TickFn)&Player::Tick, (EventFn)&Player::OnWillie, 0, (TickFn)(plat ? &Player::FollowPlatform : &Player::StickToGround));
    SetSprite(SPR_KLAY_PU_SUPERWILLIE, 1);
    SetQueued((TickFn)&Player::SuperWillieLand);
}
void Player::WakeUp() {
    velY = 0;
    carryX = 0;
    SetHandlers((TickFn)&Player::Tick, (EventFn)&Player::OnClipEnd, (TickFn)&Player::IdleInput, (TickFn)(plat ? &Player::RidePlatform : &Player::WallMove));
    SetSprite(SPR_KLAY_WAKE_UP, 1);
    SetQueued((TickFn)&Player::Idle);
}
void Player::RunStopUnused() {
    carryX = 0;
    SetHandlers((TickFn)&Player::Tick, (EventFn)&Player::OnEventClip, (TickFn)&Player::IdleInput, (TickFn)(plat ? &Player::RidePlatform : &Player::WallMove));
    SetSprite(SPR_KLAY_RUN_STOP, 1);
    SetQueued((TickFn)&Player::Idle);
}
void Player::HurtStanding() {
    carryX = 0;
    invuln = 0x78;
    SetHandlers((TickFn)&Player::Tick, (EventFn)&Player::OnEventClip, 0, (TickFn)(plat ? &Player::RidePlatform : &Player::WallMove));
    SetSprite(SPR_KLAY_HURT_NORMAL, 1);
    SetQueued((TickFn)&Player::Idle);
}
void Player::Die() {
    g_pGameState->canPause = 0;
    dying = 1;
    ctx->SetBlend(1);
    SetHandlers((TickFn)&Player::Tick, (EventFn)&Player::OnDead, 0, (TickFn)&Player::MoveByStep);
    SetSprite(SPR_KLAY_DIE_EXPLODE, 1);
    invuln = 0;
    deathLoops = 1;
}
void Player::Bounce() {
    g_pGameState->bouncing = 1;
    SetHandlers((TickFn)&Player::CooldownTick, (EventFn)&Player::OnAirEvent, (TickFn)&Player::AirInput, (TickFn)&Player::AirMove);
    SetSprite(SPR_KLAY_JUMP_NORMAL, 1);
    SetLoops(1);
    SetLoopByCue(0x01084280);
    SetLastByCue(0x02421405);
    SetOnExit((TickFn)&Player::ClearBounceFlag);
}
void Player::ContinueShootStandingFromDuck() {
    shotY = -0x28;
    isShooting = 1;
    carryX = 0;
    velY = 0;
    SetTick((TickFn)&Player::Tick);
    SetEvent((EventFn)&Player::OnShoot);
    SetInput((TickFn)&Player::IdleInput);
    if (plat) SetRender((TickFn)&Player::RidePlatform);
    else SetRender((TickFn)&Player::WallMove);
    SwapSprite(SPR_KLAY_SHOOT_STANDING, 1);
    SetQueued((TickFn)&Player::Idle);
    SetOnExit((TickFn)&Player::StopShooting);
}
void Player::ContinueShootDucking() {
    shotY = -0x17;
    isShooting = 1;
    SetTick((TickFn)&Player::Tick);
    SetEvent((EventFn)&Player::OnShoot);
    SetInput((TickFn)&Player::DuckInput);
    if (plat) SetRender((TickFn)&Player::RidePlatform);
    else SetRender((TickFn)&Player::WallMove);
    SwapSprite(SPR_KLAY_SHOOT_DUCKING, 1);
    SetQueued((TickFn)&Player::DuckIdle);
    SetOnExit((TickFn)&Player::StopShooting);
}
void Player::ShowGlow() {
    Point pos;
    pos.x = D_8009C2E0[glowStep].x;
    if (flipX) pos.x = -pos.x;
    pos.x += x;
    pos.y = y + D_8009C2E0[glowStep].y;
    Particle *glow = new Particle(SPR_FX_UNIVERSE_ENEMA_GLOW, pos, flipX, scaleX, 0x3D4, 0);
    glow->ctx->SetBlend(1);
    g_pGameState->Add(glow);
    glowStep++;
}
void Player::IdleHandlers() {
    SetHandlers((TickFn)&Player::IdleTick, (EventFn)&Player::OnEvent, (TickFn)&Player::IdleInput, (TickFn)(plat ? &Player::RidePlatform : &Player::WallMove));
    SetSprite(SPR_KLAY_IDLE_NORMAL, 1);
}
