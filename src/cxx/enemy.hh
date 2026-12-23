#ifndef CXX_ENEMY_HH
#define CXX_ENEMY_HH
/*
 * What all enemies share: where they came from, who has hold of them, and how
 * they go away. Files using Puff need the Particle @symbol line.
 */
#include "game.hh"
#include "events.hh"
struct Foe : Entity {
    SpawnDef *spawn; u16 timer; u8 hit, gone; Entity *attacker; /* 100, 104, 106, 108 */
    void LetGo() { if (attacker) attacker->Send(EV_GONE, 0, this); }
    void FreeSpawn() {
        if (spawn && (spawn->once & 1)) {
            spawn->flags &= ~1;
            spawn = 0;
        }
    }
    void Remove() { g_pGameState->Send(EV_GAME, 0, this); }
    void Puff(u32 image, s16 up) {
        Point pos;
        pos.x = x;
        pos.y = y - up;
        Particle *puff = new Particle(image, pos, flipX, baseScaleX, 0x3D4, 0);
        puff->ctx->SetBlend(1);
        AddEntityToSortedRenderList(g_pGameState, puff);
    }
};
#endif
