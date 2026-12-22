/*
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol _vt.13BossWithChild  D_800116C8
 * @symbol _vt.17BossWithChildBase D_800116E8
 * @symbol _._13BossWithChild   EntityDestructor_WithChildEntityCleanup
 * @symbol _vt.10MonkeyMage     D_80011308
 * @symbol _vt.14MonkeyMageBase D_80011388
 * @symbol _._10MonkeyMage      MonkeyMageDestroyCallback
 */
#include "game.hh"

extern "C" void StopSPUVoice(s32 handle);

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

struct MonkeyMageBase : Entity { ~MonkeyMageBase() { } };
struct MonkeyMage : MonkeyMageBase {
    u8 p100[0x14];
    Entity *parts[6];                       /* 114 */
    u8 p12C[0x18];
    s32 voice;                              /* 144 */
    s16 NumParts() { return 6; }
    ~MonkeyMage();
};
MonkeyMage::~MonkeyMage() {
    StopSPUVoice(voice);
    voice = -1;
    for (s16 i = 0; i < NumParts(); i++) {
        if (parts[i]) {
            RemoveFromTickList(g_pGameState, parts[i]);
            RemoveFromRenderList(g_pGameState, parts[i]->ctx);
            RemoveEntityFromUpdateQueue(g_pGameState, parts[i]);
            delete parts[i];
        }
    }
}

extern "C" {
void JoeHeadJoeClearChildFlag(Entity *e) {
    e->ctx->visible = 0;
    g_pGameState->Send(3, 0, e);
}
void JoeHeadJoeState_HideAndNotifyGameState(Entity *e) {
    e->ctx->visible = 0;
    g_pGameState->Send(3, 0, e);
}
void EntityTickCollisionNotify(Entity *e) {
    EntityUpdateCallback(e);
    if (CollisionCheckWrapper(e, 2, 0x1000, 1)) g_pGameState->Send(3, 0, e);
}
void ProjectileEntityTick(Entity *e) {
    EntityUpdateCallback(e);
    if (IsEntityOffScreen(e)) g_pGameState->Send(3, 0, e);
    CollisionCheckWrapper(e, 2, 0x1000, 1);
}
}
