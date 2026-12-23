/*
 * A text box bobs up and down until it is read.
 */
#include "game.hh"
#include "events.hh"
#include "object.hh"
extern "C" { extern s16 D_8009B684[16]; }
void TextBox::Tick() {
    if (g_pGameState->frame & 1) {
        y += D_8009B684[step];
        back->y = y;
        if (++step >= 16) step = 0;
    }
    EntityUpdateCallback(this);
    if (CheckEntityBoxCollision(this, 2)) {
        spawn->flags |= 2;
        read = 1;
    }
    if (IsGone()) {
        if (spawn && !read) {
            spawn->flags &= ~1;
            spawn = 0;
        }
        g_pGameState->Send(EV_REMOVE, 0, this);
    }
}
