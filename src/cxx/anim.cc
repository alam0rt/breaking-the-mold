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
u8 Entity::TileAt(s16 x, s16 y) {
    return g_pGameState->TileAt(ToWorldX(x), ToWorldY(y));
}
