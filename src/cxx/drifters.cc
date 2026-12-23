/*
 * Lets something small drift past every second or so.
 *
 * @symbol __7Drifterissii InitShrapnel
 */
#include "game.hh"
#include "events.hh"
extern "C" u8 IsEntityOffScreen_EntityLoop(GameState *gs, void *info);
struct Drifter : Entity { u8 p100[0x14]; Drifter(s32 scale, s16 px, s16 py, s32 vx, s32 vy); };
struct DrifterSource : EntityBase {
    Point at; u16 wait, p22; SpawnDef *spawn; s32 parallaxX, parallaxY; /* 1C, 20, 24, 28 */
    void Tick() asm("SpawnerEntityTickCallback");
};
void DrifterSource::Tick() {
    if (--wait == 0) {
        s16 px = (at.x << 15) / parallaxX;
        s16 py = (at.y << 15) / parallaxY;
        AddEntityToSortedRenderList(g_pGameState, new Drifter(0x8000, px, py, 0, 0));
        wait = (rand() & 0x7F) + 8;
    }
    if (spawn && IsEntityOffScreen_EntityLoop(g_pGameState, spawn)) {
        spawn->flags &= ~1;
        spawn = 0;
        g_pGameState->Send(EV_GAME, 1, (Entity *)this);
    }
}
