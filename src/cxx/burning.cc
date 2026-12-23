/*
 * A Jump Monkey's shot: harmless at first, gone after a while.
 *
 * @const ProjectileEnterActiveState D_800A5C88
 */
#include "game.hh"
#include "events.hh"
#include "shot.hh"
void TimedShot::Tick() {
    EntityUpdateCallback(this);
    if (straight == 0 || --straight == 0) {
        if (CollisionCheckWrapper(this, 2, EV_HURT, 1)) g_pGameState->Send(EV_REMOVE, 0, this);
    }
    if (gone) g_pGameState->Send(EV_REMOVE, 0, this);
    else if (life && --life == 0) EntitySetState(this, (TickFn)&TimedShot::GoOut);
}
