/*
 * Per-state input handlers. Each picks the next player state from the pad.
 *
 * Pooled &Player::X literals, still in .sdata of playst.c:
 * @const PlayerStateInit_ContinueShootJumping D_800A5E00
 * @const PlayerStateInit_ShootRunning D_800A5E38
 * @const PlayerStateInit_Jump D_800A5DB0
 * @const PlayerStateInit_ContinueShootStandingFromRun D_800A5E40
 * @const PlayerStateInit_RunStop D_800A5E48
 * @const PlayerStateInit_Run D_800A5E58
 * @const PlayerStateInit_ShootDucking D_800A5E88
 * @const PlayerStateInit_DuckTurn D_800A5E90
 * @const PlayerStateInit_ContinueShootStandingFromDuck D_800A5E98
 * @const PlayerStateInit_DuckGetUp D_800A5EA0
 * @const PlayerStateInit_ContinueShootRunning D_800A5E08
 * @const PlayerStateInit_Turn D_800A5E18
 * @const PlayerStateInit_PushWallRelease D_800A5E60
 * @const PlayerStateInit_ShootStanding D_800A5DF8
 * @const PlayerStateInit_RunStart D_800A5E10
 * @const PlayerStateInit_PushWall D_800A5E20
 * @const PlayerStateInit_ContinueShootDucking D_800A5E28
 * @const PlayerStateInit_DuckDown D_800A5E30
 * @const PlayerStateInit_ShootJumping D_800A5E68
 * @const PlayerStateInit_ChuteOpen D_800A5E70
 * @const PlayerStateInit_ChuteClose D_800A5E78
 * @const PlayerStateInit_ChuteTurn D_800A5E80
 * @const PlayerStateInit_Idle D_800A5D20
 * @const PlayerStateInit_RunFast D_800A5E50
 * @const PlayerStateInit_JumpOffPole D_800A5EA8
 * @const PlayerStateInit_ClimbPoleUp D_800A5EB0
 * @const PlayerStateInit_ClimbPoleDown D_800A5EB8
 */
#include "game.hh"
#include "asset_names.hh"


/* Can the player stand up or jump here? */
static inline u8 HasHeadroom(Player *p) {
    u8 tile = EntityApplyMovementCallbacks(p, p->x, p->y - 0x40);
    p->IsLethal(&tile);
    return tile != 0x65;
}

static inline u8 IsPole(Player *p, s16 dy) {
    u8 tile = EntityApplyMovementCallbacks(p, p->x, p->y + dy);
    p->IsLethal(&tile);
    return tile == 0x7D;
}

/* Any of the four shoulder buttons. */
static inline u8 PressedShoulder(Player *p) {
    u8 any = 0;
    u16 pressed = p->pInput->pressed;
    if (pressed & 4) any = 1;
    else if (pressed & 1) any = 1;
    else if (pressed & 8) any = 1;
    else if (pressed & 2) any = 1;
    return any;
}

void Player::IdleInput() {
    if (g_pPlayerState->bullets && (pInput->pressed & shootButton)) {
        if (isShooting) shotQueued = 1;
        else SetState((TickFn)&Player::ShootStanding);
    } else if (pInput->pressed & jumpButton) {
        if (HasHeadroom(this)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootJumping);
            else SetState((TickFn)&Player::Jump);
        }
    } else if (!UsePowerup()) {
        if (pInput->held & 0x2000) {
            if (CanMove(0)) {
                if (isShooting) {
                    flipX = 0;
                    SetState((TickFn)&Player::ContinueShootRunning);
                } else if (flipX == 0) SetState((TickFn)&Player::RunStart);
                else {
                    flipX = 0;
                    SetState((TickFn)&Player::Turn);
                }
            } else if (!isShooting && state != (TickFn)&Player::PushWall) {
                flipX = 0;
                SetState((TickFn)&Player::PushWall);
            }
        } else if (pInput->held & 0x8000) {
            if (CanMove(1)) {
                if (isShooting) {
                    flipX = 1;
                    SetState((TickFn)&Player::ContinueShootRunning);
                } else if (flipX == 1) SetState((TickFn)&Player::RunStart);
                else {
                    flipX = 1;
                    SetState((TickFn)&Player::Turn);
                }
            } else if (!isShooting && state != (TickFn)&Player::PushWall) {
                flipX = 1;
                SetState((TickFn)&Player::PushWall);
            }
        } else if (pInput->held & 0x4000) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootDucking);
            else SetState((TickFn)&Player::DuckDown);
        }
    }
}

void Player::AirInput() {
    if (PressedShoulder(this)) Play(FX_BUTTON_BUZZER);
    if (!drifting && g_pPlayerState->bullets && (pInput->pressed & shootButton)) {
        if (isShooting) shotQueued = 1;
        else SetState((TickFn)&Player::ShootJumping);
    } else if (pInput->pressed & jumpButton) timer13C = 10;
    if (pInput->held & jumpButton) {
        if (bird && velY > 0 && !drifting) SetState((TickFn)&Player::ChuteOpen);
    } else if (drifting) SetState((TickFn)&Player::ChuteClose);
    if (jumpHold) {
        jumpHold--;
        velX = altSpeed;
    } else if (pInput->held & 0x2000) {
        velX = maxVel;
        if (drifting && flipX) {
            flipX = 0;
            SetState((TickFn)&Player::ChuteTurn);
        } else flipX = 0;
    } else if (pInput->held & 0x8000) {
        velX = -maxVel;
        if (drifting && !flipX) {
            flipX = 1;
            SetState((TickFn)&Player::ChuteTurn);
        } else flipX = 1;
    }
    if (bounceLock) {
        bounceLock--;
        landingTimer--;
        cushion = -0x1200;
    } else if (landingTimer) {
        landingTimer--;
        if (pInput->held & jumpButton) cushion = -0x1200;
        else if (velY < -0x48000) velY = -0x48000;
    }
}

void Player::JumpInput() {
    if (PressedShoulder(this)) Play(FX_BUTTON_BUZZER);
    if (g_pPlayerState->bullets && (pInput->pressed & shootButton)) {
        if (isShooting) shotQueued = 1;
        else SetState((TickFn)&Player::ShootJumping);
    } else if (pInput->pressed & jumpButton) timer13C = 10;
    if (pInput->held & jumpButton) {
        if (bird && velY > 0 && !drifting) SetState((TickFn)&Player::ChuteOpen);
    } else if (drifting) SetState((TickFn)&Player::ChuteClose);
    if (jumpHold) {
        jumpHold--;
        velX = altSpeed;
    } else if (pInput->held & 0x2000) {
        flipX = 0;
        velX = maxVel;
    } else if (pInput->held & 0x8000) {
        flipX = 1;
        velX = -maxVel;
    }
    if (bounceLock) {
        bounceLock--;
        landingTimer--;
        cushion = -0x1200;
    } else if (landingTimer) {
        landingTimer--;
        if (pInput->held & jumpButton) cushion = -0x1200;
    } else if (jumpBuf) {
        jumpBuf--;
        if (pInput->pressed & jumpButton) {
            if (bounces == 2) landingTimer = jumpBuf + 5;
            else landingTimer = jumpBuf;
            cushion = -0x1200;
            jumpBuf = 0;
        }
    }
}

void Player::PoleInput() {
    if (PressedShoulder(this)) Play(FX_BUTTON_BUZZER);
    if (pInput->pressed & jumpButton) {
        if (HasHeadroom(this)) {
            if (pInput->held & 0x8000) SetFlipX(1);
            else if (pInput->held & 0x2000) SetFlipX(0);
            SetState((TickFn)&Player::JumpOffPole);
        }
    } else if ((pInput->held & 0x1000) && IsPole(this, -0x41)) SetState((TickFn)&Player::PoleUp);
    else if ((pInput->held & 0x4000) && IsPole(this, 1)) SetState((TickFn)&Player::PoleDown);
    else if (pInput->pressed & 0x8000) g_pGameState->lookBehind = !flipX;
    else if (pInput->pressed & 0x2000) g_pGameState->lookBehind = flipX;
}

void Player::RunFastInput() {
    u16 fwd = 0x2000;
    if (flipX) fwd = 0x8000;
    if (g_pPlayerState->bullets && (pInput->pressed & shootButton)) {
        if (isShooting) shotQueued = 1;
        else SetState((TickFn)&Player::ShootRunning);
    } else if (pInput->pressed & jumpButton) {
        if (HasHeadroom(this)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootJumping);
            else SetState((TickFn)&Player::Jump);
        }
    } else if (!UsePowerup()) {
        if (!(pInput->held & fwd)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootStandingFromRun);
            else SetState((TickFn)&Player::RunStop);
        } else if (!(pInput->held & runButton)) SetState((TickFn)&Player::Run);
    }
}

void Player::PushInput() {
    u16 fwd = 0x2000, back = 0x8000;
    if (flipX) {
        fwd = 0x8000;
        back = 0x2000;
    }
    if (g_pPlayerState->bullets && (pInput->pressed & shootButton)) {
        if (isShooting) shotQueued = 1;
        else SetState((TickFn)&Player::ShootRunning);
    } else if (pInput->pressed & jumpButton) {
        if (HasHeadroom(this)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootJumping);
            else SetState((TickFn)&Player::Jump);
        }
    } else if (!UsePowerup()) {
        if (pInput->held & back) {
            if (CanMove(!flipX)) {
                flipX = !flipX;
                if (isShooting) SetState((TickFn)&Player::ContinueShootRunning);
                else SetState((TickFn)&Player::Turn);
            }
        } else if (!(pInput->held & fwd)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootStandingFromRun);
            else SetState((TickFn)&Player::PushWallRelease);
        }
    }
}

void Player::DuckInput() {
    if (g_pPlayerState->bullets && (pInput->pressed & shootButton)) {
        if (isShooting) shotQueued = 1;
        else SetState((TickFn)&Player::ShootDucking);
    } else if (pInput->pressed & jumpButton) {
        if (HasHeadroom(this)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootJumping);
            else SetState((TickFn)&Player::Jump);
        }
    } else if (pInput->pressed & 0x8000) {
        if (!flipX) {
            flipX = 1;
            SetState((TickFn)&Player::DuckTurn);
        }
    } else if (pInput->pressed & 0x2000) {
        if (flipX) {
            flipX = 0;
            SetState((TickFn)&Player::DuckTurn);
        }
    } else if (!UsePowerup()) {
        if (!(pInput->held & 0x4000)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootStandingFromDuck);
            else SetState((TickFn)&Player::DuckGetUp);
        }
    }
}

void Player::RunInput() {
    s32 forward = 0x2000;
    if (flipX) forward = 0x8000;
    if (g_pPlayerState->bullets && (pInput->pressed & shootButton)) {
        if (isShooting) shotQueued = 1;
        else SetState((TickFn)&Player::ShootRunning);
    } else if (pInput->pressed & jumpButton) {
        if (HasHeadroom(this)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootJumping);
            else SetState((TickFn)&Player::Jump);
        }
    } else if (!UsePowerup()) {
        s32 held = pInput->held;
        if (!(forward & held)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootStandingFromRun);
            if ((u16)runTicks < 12) SetState((TickFn)&Player::Idle);
            else SetState((TickFn)&Player::RunStop);
        } else if (runButton & held) SetState((TickFn)&Player::RunFast);
    }
}
void Player::RunStartInput() {
    s32 forward = 0x2000;
    if (flipX) forward = 0x8000;
    if (g_pPlayerState->bullets && (pInput->pressed & shootButton)) {
        if (isShooting) shotQueued = 1;
        else SetState((TickFn)&Player::ShootRunning);
    } else if (pInput->pressed & jumpButton) {
        if (HasHeadroom(this)) {
            if (isShooting) SetState((TickFn)&Player::ContinueShootJumping);
            else SetState((TickFn)&Player::Jump);
        }
    } else if (!UsePowerup() && !(forward & pInput->held)) {
        if (isShooting) SetState((TickFn)&Player::ContinueShootStandingFromRun);
        else if (state == (TickFn)&Player::RunStart) SetState((TickFn)&Player::Idle);
        else if (state != (TickFn)&Player::Turn && (u16)runTicks < 12) SetState((TickFn)&Player::Idle);
        else if (state != (TickFn)&Player::Turn) SetState((TickFn)&Player::RunStop);
    }
}
