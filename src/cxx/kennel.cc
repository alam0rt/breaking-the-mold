/*
 * Lets out a bad dog every two seconds, three kinds in turn.
 *
 * @symbol __6BadDogssUcUci InitBadDog
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "shot.hh"
void EnemySpawner::Tick() {
    if (--wait == 0) {
        PlaySoundEffect(FX_SKULL_FIRE_02, at.x - g_pGameState->CamX(), 0);
        Point pos;
        pos.x = at.x - 0x23;
        pos.y = at.y - 0x14;
        AddEntityToSortedRenderList(g_pGameState, new BadDog(pos.x, pos.y, 1, kind, 0x10000));
        if (++kind >= 3) kind = 0;
        wait = 120;
    }
    if (spawn && IsEntityOffScreen_EntityLoop(g_pGameState, spawn)) {
        spawn->flags &= ~1;
        spawn = 0;
        g_pGameState->Send(EV_GAME, 1, (Entity *)this);
    }
}
