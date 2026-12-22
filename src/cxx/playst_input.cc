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
 */
#include "game.hh"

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
    void PushWallRelease() asm("PlayerStateInit_PushWallRelease");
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

extern "C" {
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
}
