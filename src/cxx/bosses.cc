/*
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol _vt.10MonkeyMage     D_80011308
 * @symbol _vt.14MonkeyMageBase D_80011388
 * @symbol _._10MonkeyMage      MonkeyMageDestroyCallback
 */
#include "game.hh"

extern "C" void StopSPUVoice(s32 handle);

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

struct TimedEffect : Entity { u8 p100, expired, timer; };   /* 101, 102 */

extern "C" {
void EntityTickWithTimer(TimedEffect *e) {
    if (e->timer && --e->timer == 0) EntityProcessCallbackQueue(e);
    EntityUpdateCallback(e);
    if (e->expired) g_pGameState->Send(3, 0, e);
}
}
