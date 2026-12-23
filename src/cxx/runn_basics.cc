/*
 * Klaymen running from the Ynts' submarine: the simple parts.
 *
 * @symbol _._6Entity          DestroyEntityAndFreeMemory
 * @symbol _vt.6Runner         D_80011DB4
 * @symbol _._6Runner          EntityDestructor_WithSPUStopAndFree
 * @symbol _vt.5Plain          D_80011DF4
 * @symbol _._5Plain           FinnDestroyCallback_Simple
 * @symbol __dl__5PlainPvUi    FreeEntityNoTeardown_800740d0
 * @const RunnSetActiveState D_800A6004
 */
#include "game.hh"

struct Runner : Entity {
    Pad *input; s32 p104;                   /* 100 */
    u8 busy, p109[3];                       /* 108 */
    s32 voice;                              /* 10C */
    void Hit() asm("RunnSetActiveState");
    s32 OnTouch(u16 ev, s32 arg, Entity *from) asm("RunnEventHandler_TouchTrigger");
    ~Runner();
};
Runner::~Runner() {
    StopSPUVoice(voice);
    voice = -1;
}
extern "C" {
void RunnSteeringTick(Runner *r);
void EntityTick_ScaledSpriteWithSound(Runner *r) {
    UpdateEntitySoundPanning(r, r->voice);
    RunnSteeringTick(r);
    EntityUpdateCallback(r);
}
s32 RunnEventHandler_TouchTrigger(Runner *r, u16 ev) {
    if (ev == 0x1000) EntitySetState(r, (TickFn)&Runner::Hit);
    return 0;
}
s32 RunnEventHandler_TriggerWithCallback(Runner *r, u16 ev) {
    if (ev == 0x1000) EntitySetState(r, (TickFn)&Runner::Hit);
    if (ev == 2) EntityProcessCallbackQueue(r);
    return 0;
}
s32 RunnEventHandler_QueueProcess(Runner *r, u16 ev) {
    if (ev == 2) EntityProcessCallbackQueue(r);
    return 0;
}
void RunnSetIdleState(Runner *r) {
    r->busy = 0;
    r->SetEvent((EventFn)&Runner::OnTouch);
    SetEntitySpriteId(r, 0x0C01C014, 1);
}
Pad *RunnGetInput(Runner *r) { return r->input; }
void RunnSetInput(Runner *r, Pad *pad) { r->input = pad; }
void NopStub_8007408c(void) { }
void NopStub_80074094(void) { }
}
#include "plain.hh"
