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

struct PlayerInputStates : Player {
    void ContinueShootJumping() asm("PlayerStateInit_ContinueShootJumping");
    void ShootRunning() asm("PlayerStateInit_ShootRunning");
    void Jump() asm("PlayerStateInit_Jump");
    void ContinueShootStandingFromRun() asm("PlayerStateInit_ContinueShootStandingFromRun");
    void RunStop() asm("PlayerStateInit_RunStop");
    void Run() asm("PlayerStateInit_Run");
    void ShootDucking() asm("PlayerStateInit_ShootDucking");
    void DuckTurn() asm("PlayerStateInit_DuckTurn");
    void ContinueShootStandingFromDuck() asm("PlayerStateInit_ContinueShootStandingFromDuck");
    void DuckGetUp() asm("PlayerStateInit_DuckGetUp");
    void ContinueShootRunning() asm("PlayerStateInit_ContinueShootRunning");
    void Turn() asm("PlayerStateInit_Turn");
    void RunFast() asm("PlayerStateInit_RunFast");
    void LeavePole() asm("PlayerStateInit_JumpOffPole");
    void PoleUp() asm("PlayerStateInit_ClimbPoleUp");
    void PoleDown() asm("PlayerStateInit_ClimbPoleDown");
    void PushWallRelease() asm("PlayerStateInit_PushWallRelease");
    void ShootStanding() asm("PlayerStateInit_ShootStanding");
    void RunStart() asm("PlayerStateInit_RunStart");
    void ContinueShootDucking() asm("PlayerStateInit_ContinueShootDucking");
    void DuckDown() asm("PlayerStateInit_DuckDown");
    void ShootJumping() asm("PlayerStateInit_ShootJumping");
    void ChuteOpen() asm("PlayerStateInit_ChuteOpen");
    void ChuteClose() asm("PlayerStateInit_ChuteClose");
    void ChuteTurn() asm("PlayerStateInit_ChuteTurn");
};

extern "C" {
extern u16 g_JumpPressMask asm("D_800A596C");
extern u16 g_ShootButtonMask asm("D_800A596E");
extern u16 g_RunButtonMask asm("D_800A5970");
void CheckTileCollisionOverride(Entity *e, u8 *t);
u8 TryActivatePowerup(Player *p);
u8 CheckWallCollision(Player *p, u8 left);
}

/* Can the player stand up or jump here? */
static inline u8 HasHeadroom(Player *p) {
    u8 tile = EntityApplyMovementCallbacks(p, p->x, p->y - 0x40);
    CheckTileCollisionOverride(p, &tile);
    return tile != 0x65;
}

static inline u8 IsPole(Player *p, s16 dy) {
    u8 tile = EntityApplyMovementCallbacks(p, p->x, p->y + dy);
    CheckTileCollisionOverride(p, &tile);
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

extern "C" {
void PlayerCallback_IdleInputHandler(Player *p) {
    if (g_pPlayerState->bullets && (p->pInput->pressed & g_ShootButtonMask)) {
        if (p->isShooting) p->shotQueued = 1;
        else EntitySetState(p, (TickFn)&PlayerInputStates::ShootStanding);
    } else if (p->pInput->pressed & g_JumpPressMask) {
        if (HasHeadroom(p)) {
            if (p->isShooting) EntitySetState(p, (TickFn)&PlayerInputStates::ContinueShootJumping);
            else EntitySetState(p, (TickFn)&PlayerInputStates::Jump);
        }
    } else if (!TryActivatePowerup(p)) {
        if (p->pInput->held & 0x2000) {
            if (CheckWallCollision(p, 0)) {
                if (p->isShooting) {
                    p->flipX = 0;
                    EntitySetState(p, (TickFn)&PlayerInputStates::ContinueShootRunning);
                } else if (p->flipX == 0) EntitySetState(p, (TickFn)&PlayerInputStates::RunStart);
                else {
                    p->flipX = 0;
                    EntitySetState(p, (TickFn)&PlayerInputStates::Turn);
                }
            } else if (!p->isShooting && p->state != (TickFn)&Player::PushWall) {
                p->flipX = 0;
                EntitySetState(p, (TickFn)&Player::PushWall);
            }
        } else if (p->pInput->held & 0x8000) {
            if (CheckWallCollision(p, 1)) {
                if (p->isShooting) {
                    p->flipX = 1;
                    EntitySetState(p, (TickFn)&PlayerInputStates::ContinueShootRunning);
                } else if (p->flipX == 1) EntitySetState(p, (TickFn)&PlayerInputStates::RunStart);
                else {
                    p->flipX = 1;
                    EntitySetState(p, (TickFn)&PlayerInputStates::Turn);
                }
            } else if (!p->isShooting && p->state != (TickFn)&Player::PushWall) {
                p->flipX = 1;
                EntitySetState(p, (TickFn)&Player::PushWall);
            }
        } else if (p->pInput->held & 0x4000) {
            if (p->isShooting) EntitySetState(p, (TickFn)&PlayerInputStates::ContinueShootDucking);
            else EntitySetState(p, (TickFn)&PlayerInputStates::DuckDown);
        }
    }
}

void PlayerCallback_JumpInputAndCounters(Player *p) {
    if (PressedShoulder(p)) PlayEntityPositionSound(p, FX_BUTTON_BUZZER);
    if (!p->drifting && g_pPlayerState->bullets && (p->pInput->pressed & g_ShootButtonMask)) {
        if (p->isShooting) p->shotQueued = 1;
        else EntitySetState(p, (TickFn)&PlayerInputStates::ShootJumping);
    } else if (p->pInput->pressed & g_JumpPressMask) p->timer13C = 10;
    if (p->pInput->held & g_JumpPressMask) {
        if (p->bird && p->velY > 0 && !p->drifting) EntitySetState(p, (TickFn)&PlayerInputStates::ChuteOpen);
    } else if (p->drifting) EntitySetState(p, (TickFn)&PlayerInputStates::ChuteClose);
    if (p->jumpHold) {
        p->jumpHold--;
        p->velX = p->altSpeed;
    } else if (p->pInput->held & 0x2000) {
        p->velX = p->maxVel;
        if (p->drifting && p->flipX) {
            p->flipX = 0;
            EntitySetState(p, (TickFn)&PlayerInputStates::ChuteTurn);
        } else p->flipX = 0;
    } else if (p->pInput->held & 0x8000) {
        p->velX = -p->maxVel;
        if (p->drifting && !p->flipX) {
            p->flipX = 1;
            EntitySetState(p, (TickFn)&PlayerInputStates::ChuteTurn);
        } else p->flipX = 1;
    }
    if (p->bounceLock) {
        p->bounceLock--;
        p->landingTimer--;
        p->cushion = -0x1200;
    } else if (p->landingTimer) {
        p->landingTimer--;
        if (p->pInput->held & g_JumpPressMask) p->cushion = -0x1200;
        else if (p->velY < -0x48000) p->velY = -0x48000;
    }
}

void PlayerCallback_JumpTickHandler(Player *p) {
    if (PressedShoulder(p)) PlayEntityPositionSound(p, FX_BUTTON_BUZZER);
    if (g_pPlayerState->bullets && (p->pInput->pressed & g_ShootButtonMask)) {
        if (p->isShooting) p->shotQueued = 1;
        else EntitySetState(p, (TickFn)&PlayerInputStates::ShootJumping);
    } else if (p->pInput->pressed & g_JumpPressMask) p->timer13C = 10;
    if (p->pInput->held & g_JumpPressMask) {
        if (p->bird && p->velY > 0 && !p->drifting) EntitySetState(p, (TickFn)&PlayerInputStates::ChuteOpen);
    } else if (p->drifting) EntitySetState(p, (TickFn)&PlayerInputStates::ChuteClose);
    if (p->jumpHold) {
        p->jumpHold--;
        p->velX = p->altSpeed;
    } else if (p->pInput->held & 0x2000) {
        p->flipX = 0;
        p->velX = p->maxVel;
    } else if (p->pInput->held & 0x8000) {
        p->flipX = 1;
        p->velX = -p->maxVel;
    }
    if (p->bounceLock) {
        p->bounceLock--;
        p->landingTimer--;
        p->cushion = -0x1200;
    } else if (p->landingTimer) {
        p->landingTimer--;
        if (p->pInput->held & g_JumpPressMask) p->cushion = -0x1200;
    } else if (p->jumpBuf) {
        p->jumpBuf--;
        if (p->pInput->pressed & g_JumpPressMask) {
            if (p->bounces == 2) p->landingTimer = p->jumpBuf + 5;
            else p->landingTimer = p->jumpBuf;
            p->cushion = -0x1200;
            p->jumpBuf = 0;
        }
    }
}

void PlayerCallback_ClimbPoleInputHandler(Player *p) {
    if (PressedShoulder(p)) PlayEntityPositionSound(p, FX_BUTTON_BUZZER);
    if (p->pInput->pressed & g_JumpPressMask) {
        if (HasHeadroom(p)) {
            if (p->pInput->held & 0x8000) SetEntityFacingDirection(p, 1);
            else if (p->pInput->held & 0x2000) SetEntityFacingDirection(p, 0);
            EntitySetState(p, (TickFn)&PlayerInputStates::LeavePole);
        }
    } else if ((p->pInput->held & 0x1000) && IsPole(p, -0x41)) EntitySetState(p, (TickFn)&PlayerInputStates::PoleUp);
    else if ((p->pInput->held & 0x4000) && IsPole(p, 1)) EntitySetState(p, (TickFn)&PlayerInputStates::PoleDown);
    else if (p->pInput->pressed & 0x8000) g_pGameState->lookBehind = !p->flipX;
    else if (p->pInput->pressed & 0x2000) g_pGameState->lookBehind = p->flipX;
}

void PlayerCallback_RunFastInputHandler(Player *p) {
    u16 fwd = 0x2000;
    if (p->flipX) fwd = 0x8000;
    if (g_pPlayerState->bullets && (p->pInput->pressed & g_ShootButtonMask)) {
        if (p->isShooting) p->shotQueued = 1;
        else EntitySetState(p, (TickFn)&PlayerInputStates::ShootRunning);
    } else if (p->pInput->pressed & g_JumpPressMask) {
        if (HasHeadroom(p)) {
            if (p->isShooting) EntitySetState(p, (TickFn)&PlayerInputStates::ContinueShootJumping);
            else EntitySetState(p, (TickFn)&PlayerInputStates::Jump);
        }
    } else if (!TryActivatePowerup(p)) {
        if (!(p->pInput->held & fwd)) {
            if (p->isShooting) EntitySetState(p, (TickFn)&PlayerInputStates::ContinueShootStandingFromRun);
            else EntitySetState(p, (TickFn)&PlayerInputStates::RunStop);
        } else if (!(p->pInput->held & g_RunButtonMask)) EntitySetState(p, (TickFn)&PlayerInputStates::Run);
    }
}

void PlayerCallback_PushWallInputHandler(Player *p) {
    u16 fwd = 0x2000, back = 0x8000;
    if (p->flipX) {
        fwd = 0x8000;
        back = 0x2000;
    }
    if (g_pPlayerState->bullets && (p->pInput->pressed & g_ShootButtonMask)) {
        if (p->isShooting) p->shotQueued = 1;
        else EntitySetState(p, (TickFn)&PlayerInputStates::ShootRunning);
    } else if (p->pInput->pressed & g_JumpPressMask) {
        if (HasHeadroom(p)) {
            if (p->isShooting) EntitySetState(p, (TickFn)&PlayerInputStates::ContinueShootJumping);
            else EntitySetState(p, (TickFn)&PlayerInputStates::Jump);
        }
    } else if (!TryActivatePowerup(p)) {
        if (p->pInput->held & back) {
            if (CheckWallCollision(p, !p->flipX)) {
                p->flipX = !p->flipX;
                if (p->isShooting) EntitySetState(p, (TickFn)&PlayerInputStates::ContinueShootRunning);
                else EntitySetState(p, (TickFn)&PlayerInputStates::Turn);
            }
        } else if (!(p->pInput->held & fwd)) {
            if (p->isShooting) EntitySetState(p, (TickFn)&PlayerInputStates::ContinueShootStandingFromRun);
            else EntitySetState(p, (TickFn)&PlayerInputStates::PushWallRelease);
        }
    }
}

void PlayerCallback_DuckInputHandler(Player *p) {
    if (g_pPlayerState->bullets && (p->pInput->pressed & g_ShootButtonMask)) {
        if (p->isShooting) p->shotQueued = 1;
        else EntitySetState(p, (TickFn)&PlayerInputStates::ShootDucking);
    } else if (p->pInput->pressed & g_JumpPressMask) {
        if (HasHeadroom(p)) {
            if (p->isShooting) EntitySetState(p, (TickFn)&PlayerInputStates::ContinueShootJumping);
            else EntitySetState(p, (TickFn)&PlayerInputStates::Jump);
        }
    } else if (p->pInput->pressed & 0x8000) {
        if (!p->flipX) {
            p->flipX = 1;
            EntitySetState(p, (TickFn)&PlayerInputStates::DuckTurn);
        }
    } else if (p->pInput->pressed & 0x2000) {
        if (p->flipX) {
            p->flipX = 0;
            EntitySetState(p, (TickFn)&PlayerInputStates::DuckTurn);
        }
    } else if (!TryActivatePowerup(p)) {
        if (!(p->pInput->held & 0x4000)) {
            if (p->isShooting) EntitySetState(p, (TickFn)&PlayerInputStates::ContinueShootStandingFromDuck);
            else EntitySetState(p, (TickFn)&PlayerInputStates::DuckGetUp);
        }
    }
}

void PlayerCallback_RunInputHandler(Player *p) {
    s32 forward = 0x2000;
    if (p->flipX) forward = 0x8000;
    if (g_pPlayerState->bullets && (p->pInput->pressed & g_ShootButtonMask)) {
        if (p->isShooting) p->shotQueued = 1;
        else EntitySetState(p, (TickFn)&PlayerInputStates::ShootRunning);
    } else if (p->pInput->pressed & g_JumpPressMask) {
        if (HasHeadroom(p)) {
            if (p->isShooting) EntitySetState(p, (TickFn)&PlayerInputStates::ContinueShootJumping);
            else EntitySetState(p, (TickFn)&PlayerInputStates::Jump);
        }
    } else if (!TryActivatePowerup(p)) {
        s32 held = p->pInput->held;
        if (!(forward & held)) {
            if (p->isShooting) EntitySetState(p, (TickFn)&PlayerInputStates::ContinueShootStandingFromRun);
            if ((u16)p->runTicks < 12) EntitySetState(p, (TickFn)&Player::PlayerStateInit_Idle);
            else EntitySetState(p, (TickFn)&PlayerInputStates::RunStop);
        } else if (g_RunButtonMask & held) EntitySetState(p, (TickFn)&PlayerInputStates::RunFast);
    }
}
void PlayerCallback_RunStartInputHandler(Player *p) {
    s32 forward = 0x2000;
    if (p->flipX) forward = 0x8000;
    if (g_pPlayerState->bullets && (p->pInput->pressed & g_ShootButtonMask)) {
        if (p->isShooting) p->shotQueued = 1;
        else EntitySetState(p, (TickFn)&PlayerInputStates::ShootRunning);
    } else if (p->pInput->pressed & g_JumpPressMask) {
        if (HasHeadroom(p)) {
            if (p->isShooting) EntitySetState(p, (TickFn)&PlayerInputStates::ContinueShootJumping);
            else EntitySetState(p, (TickFn)&PlayerInputStates::Jump);
        }
    } else if (!TryActivatePowerup(p) && !(forward & p->pInput->held)) {
        if (p->isShooting) EntitySetState(p, (TickFn)&PlayerInputStates::ContinueShootStandingFromRun);
        else if (p->state == (TickFn)&PlayerInputStates::RunStart) EntitySetState(p, (TickFn)&Player::PlayerStateInit_Idle);
        else if (p->state != (TickFn)&PlayerInputStates::Turn && (u16)p->runTicks < 12) EntitySetState(p, (TickFn)&Player::PlayerStateInit_Idle);
        else if (p->state != (TickFn)&PlayerInputStates::Turn) EntitySetState(p, (TickFn)&PlayerInputStates::RunStop);
    }
}
}
