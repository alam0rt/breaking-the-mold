#include "game.hh"

extern "C" {
void EntitySetState(Entity *e, TickFn fn) {
    e->state = 0;
    if (e->onExit) {
        TickFn f = e->onExit;
        e->onExit = 0;
        (e->*f)();
    }
    if (!e->state) {
        e->p94 = 0;
        e->queued = 0;
        e->state = fn;
        if (e->state) (e->*e->state)();
    }
}
}

/* Declared u8 in game.hh; the original returns the attribute unmasked. */
extern "C" {
s32 GetTileAttributeAtPosition(GameState *gs, s16 x, s16 y);
s32 TileAttributeAt(Entity *e, s16 x, s16 y) asm("EntityApplyMovementCallbacks");
}

extern "C" {
s32 TileAttributeAt(Entity *e, s16 x, s16 y) {
    return GetTileAttributeAtPosition(g_pGameState, e->ToWorldX(x), e->ToWorldY(y));
}
}
