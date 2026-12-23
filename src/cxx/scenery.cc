/*
 * What every platform does each frame.
 */
#include "game.hh"
#include "events.hh"
#include "platform.hh"
void Platform::Tick() {
    EntityUpdateCallback(this);
    if (hurts) CollisionCheckWrapper(this, 2, EV_HURT, 1);
    else if (pushes) CollisionCheckWrapper(this, 2, EV_PUSHED, riseY);
    s32 gone = 0;
    if (spawn && IsEntityOffScreen(this)) gone = IsEntityOffScreen_EntityLoop(g_pGameState, spawn) != 0;
    if (gone) {
        spawn->flags &= ~1;
        spawn = 0;
        g_pGameState->Send(EV_REMOVE, 0, this);
        if (beam) {
            beam->Send(EV_GONE, 0, this);
            beam = 0;
        }
    }
}
