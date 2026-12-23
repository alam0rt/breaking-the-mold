/*
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol _vt.13ClockPlatform D_800116C8
 * @symbol _vt.8Platform       D_800116E8
 * @symbol _._13ClockPlatform  EntityDestructor_WithChildEntityCleanup
 */
#include "game.hh"
#include "platform.hh"

inline Platform::~Platform() { }
ClockPlatform::~ClockPlatform() {
    if (hand) {
        RemoveFromRenderList(g_pGameState, hand->ctx);
        RemoveFromTickList(g_pGameState, hand);
        delete hand;
        hand = 0;
    }
}
