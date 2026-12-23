/*
 * A shot that lasts a set time, or until it leaves the screen or hits.
 */
#include "game.hh"
#include "events.hh"
#include "shot.hh"
void SoftBall::Tick() {
    EntityUpdateCallback(this);
    if (--life == 0) g_pGameState->Send(EV_REMOVE, 0, this);
    else if (IsEntityOffScreen(this)) g_pGameState->Send(EV_REMOVE, 0, this);
    else if (CollisionCheckWrapper(this, 2, EV_HURT, 1)) g_pGameState->Send(EV_REMOVE, 0, this);
}
