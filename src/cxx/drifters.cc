/*
 * Lets something small drift past every second or so.
 *
 * @symbol __8Shrapnelissii InitShrapnel
 */
#include "game.hh"
#include "events.hh"
#include "object.hh"
#include "effects.hh"
void DriftSource::Tick() {
    if (--wait == 0) {
        s16 px = (at.x << 15) / parallaxX;
        s16 py = (at.y << 15) / parallaxY;
        AddEntityToSortedRenderList(g_pGameState, new Shrapnel(0x8000, px, py, 0, 0));
        wait = (rand() & 0x7F) + 8;
    }
    if (spawn && IsEntityOffScreen_EntityLoop(g_pGameState, spawn)) {
        spawn->flags &= ~1;
        spawn = 0;
        g_pGameState->Send(EV_GAME, 1, (Entity *)this);
    }
}
