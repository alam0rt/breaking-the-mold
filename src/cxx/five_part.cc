/*
 * A thing in five parts, which it tells what to do.
 */
#include "game.hh"
#include "events.hh"
extern "C" u8 IsEntityOffScreen_EntityLoop(GameState *gs, void *info);
struct FivePart : Entity {
    SpawnDef *spawn; Entity *parts[5]; Drawable *extra; u8 near, hidden; /* 100, 104, 118, 11C */
    void Tick() asm("MultiPartEntityTick");
    s32 IsGone() {
        s32 gone = 0;
        if (IsEntityOffScreen(this)) {
            if (!spawn) gone = 1;
            else if (IsEntityOffScreen_EntityLoop(g_pGameState, spawn)) gone = 1;
        }
        return gone;
    }
};
void FivePart::Tick() {
    EntityUpdateCallback(this);
    if (near) {
        for (u8 i = 0; i < 5; i++) parts[i]->Send(EV_APPEAR, 0, this);
    } else {
        for (u8 i = 0; i < 5; i++) parts[i]->Send(EV_DISAPPEAR, 0, this);
    }
    if (IsGone()) {
        if (spawn) {
            spawn->flags &= ~1;
            spawn = 0;
        }
        ctx->visible = 0;
        extra->visible = 0;
        hidden = 1;
        for (u8 i = 0; i < 5; i++) parts[i]->Send(EV_GONE, 0, this);
    }
}
