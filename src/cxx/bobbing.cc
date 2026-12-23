/*
 * An icon that bobs up and down until it is touched.
 */
#include "game.hh"
#include "events.hh"
extern "C" { extern s16 D_8009B684[16]; u8 IsEntityOffScreen_EntityLoop(GameState *gs, void *info); }
struct Bobbing : Entity {
    SpawnDef *spawn; Entity *shadow; u8 phase, taken, step; /* 100, 104, 108 */
    void Tick() asm("TextBoxTickCallback");
    s32 IsGone() {
        s32 gone = 0;
        if ((g_pGameState->frame & 3) == phase && IsEntityOffScreen(this)) {
            if (!spawn) gone = 1;
            else if (IsEntityOffScreen_EntityLoop(g_pGameState, spawn)) gone = 1;
        }
        return gone;
    }
};
void Bobbing::Tick() {
    if (g_pGameState->frame & 1) {
        y += D_8009B684[step];
        shadow->y = y;
        if (++step >= 16) step = 0;
    }
    EntityUpdateCallback(this);
    if (CheckEntityBoxCollision(this, 2)) {
        spawn->flags |= 2;
        taken = 1;
    }
    if (IsGone()) {
        if (spawn && !taken) {
            spawn->flags &= ~1;
            spawn = 0;
        }
        g_pGameState->Send(EV_GAME, 0, this);
    }
}
