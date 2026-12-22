#include "game.hh"

extern "C" void RunnState_DeathAdvanceLevel(Entity *e) {
    g_pGameState->f146 = 1;
    e->SetTick(0);
    e->SetRender(0);
}
