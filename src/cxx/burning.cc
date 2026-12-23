/*
 * Something dangerous that burns for a while, then goes out.
 *
 * @const ProjectileEnterActiveState D_800A5C88
 */
#include "game.hh"
#include "events.hh"
struct Burning : Entity {
    u8 p100[4], grace, p105; u16 left; u8 out; /* 104, 106, 108 */
    void Tick() asm("EntityTick_CollisionWithTimerTransition");
    void GoOut() asm("ProjectileEnterActiveState");
};
void Burning::Tick() {
    EntityUpdateCallback(this);
    if (grace == 0 || --grace == 0) {
        if (CollisionCheckWrapper(this, 2, EV_HURT, 1)) g_pGameState->Send(EV_GAME, 0, this);
    }
    if (out) g_pGameState->Send(EV_GAME, 0, this);
    else if (left && --left == 0) EntitySetState(this, (TickFn)&Burning::GoOut);
}
