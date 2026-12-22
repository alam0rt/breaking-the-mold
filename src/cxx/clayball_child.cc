/*
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol _vt.13BossWithChild  D_800116C8
 * @symbol _vt.17BossWithChildBase D_800116E8
 * @symbol _._13BossWithChild   EntityDestructor_WithChildEntityCleanup
 */
#include "game.hh"

struct BossWithChildBase : Entity { u8 p100[0x30]; ~BossWithChildBase() { } };
struct BossWithChild : BossWithChildBase {
    Entity *child;                          /* 130 */
    ~BossWithChild();
};
BossWithChild::~BossWithChild() {
    if (child) {
        RemoveFromRenderList(g_pGameState, child->ctx);
        RemoveFromTickList(g_pGameState, child);
        delete child;
        child = 0;
    }
}
