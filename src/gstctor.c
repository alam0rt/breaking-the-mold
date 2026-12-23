#include "common.h"

#ifdef TARGET_PC
#include "Game/game_state.h"

extern GameState g_GameStateBase;
extern void DestroyEntityAndFreeResources(GameState *entity, s32 flags);
extern void InitEntityWithTableAndSprite(GameState *entity);

/* The PC port calls these wrappers explicitly rather than running the PSX
 * init/fini tables. Dtor flag 2 leaves the static object itself allocated. */
void DestroyStaticGameState(void) {
    DestroyEntityAndFreeResources(&g_GameStateBase, 2);
}

void ConstructStaticGameState(void) {
    InitEntityWithTableAndSprite(&g_GameStateBase);
}
#else
/* cc1plus generates both wrappers from the definition of g_GameStateBase. */
INCLUDE_ASM("build/cxx", DestroyStaticGameState); /* src/cxx/main.cc */
INCLUDE_ASM("build/cxx", ConstructStaticGameState); /* src/cxx/main.cc */
#endif
