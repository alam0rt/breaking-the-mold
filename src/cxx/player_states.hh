/*
 * How the player goes from one state to another. Not in player.hh: gcc puts the
 * constants for the states into every file that sees these, used or not.
 */
#ifndef PLAYER_STATES_HH
#define PLAYER_STATES_HH
#include "player.hh"
inline bool Player::IsDying() { return state == (TickFn)&Player::StartDying; }
inline bool Player::IsRunning() {
    return (TickFn)&Player::Run == state || (TickFn)&Player::RunFast == state;
}
/* Loses the Halo, then the Phart Head body, then the life. */
inline void Player::HitBy(Entity *from) {
    if (g_pPlayerState->powerups & HAS_HALO) {
        if (from->x > x) SetState((TickFn)&Player::KnockedLeft);
        else SetState((TickFn)&Player::KnockedRight);
    } else if (phartHeadTimer) SetState((TickFn)&Player::BackToBody);
    else SetState((TickFn)&Player::Die);
}
inline u8 Player::TakeHit(Entity *from) {
    if (invuln) return 0;
    HitBy(from);
    return 1;
}
inline void Player::BounceAgain() {
    if (state == (TickFn)&Player::ButtBounce || state == (TickFn)&Player::BounceJump) bounces++;
    else bounces = 0;
    SetState((TickFn)&Player::ButtBounce);
}
/* The events that zones send. */
inline s32 Player::OnZone(u16 ev, s32 arg, Entity *from) {
    s32 result = 0;
    switch (ev) {
    case EV_SHRINK: Shrink(); break;
    case EV_UNSHRINK: Unshrink(); break;
    case EV_DISAPPEAR:
        if (!dying && !levelExit) SetState((TickFn)&Player::LeaveLevel);
        break;
    case EV_APPEAR:
        x = from->x;
        y = from->Y() + 0x20;
        SetState((TickFn)&Player::EnterLevel);
        break;
    case EV_CAN_LEAVE:
        result = !dying && !levelExit;
        break;
    }
    return result;
}
#endif
