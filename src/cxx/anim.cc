#include "game.hh"

void Entity::SetState(TickFn fn) {
    state = 0;
    if (onExit) {
        TickFn f = onExit;
        onExit = 0;
        (this->*f)();
    }
    if (!state) {
        sequence = 0;
        queued = 0;
        state = fn;
        if (state) (this->*state)();
    }
}

/* Declared u8 in game.hh; the original returns the attribute unmasked. */
extern "C" {
s32 TileAttributeAt(Entity *e, s16 x, s16 y) asm("EntityApplyMovementCallbacks");
s32 TileAttributeAt(Entity *e, s16 x, s16 y) {
    return g_pGameState->TileAt(e->ToWorldX(x), e->ToWorldY(y));
}
}
