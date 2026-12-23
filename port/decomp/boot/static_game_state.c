#include "common.h"
#include "Game/game_state.h"

extern GameState g_GameStateBase;
extern void GameState_dtor(GameState *entity, s32 flags);
extern void GameState_ctor(GameState *entity);

/* The PC port calls these wrappers explicitly rather than running the PSX
 * init/fini tables. Dtor flag 2 leaves the static object itself allocated. */
void DestroyStaticGameState(void) {
    GameState_dtor(&g_GameStateBase, 2);
}

void ConstructStaticGameState(void) {
    GameState_ctor(&g_GameStateBase);
}
