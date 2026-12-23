#include "game.hh"
#include "events.hh"

extern "C" void RemoveEntityFromAllLists(GameState *gs, Entity *e);

struct Clayball : Entity {
    u8 p100[0x1C];
    Entity *indicator;                      /* 11C */
    s32 p120;
    Entity *target;                         /* 124 */
    s32 OnSpawnSignal(u16 ev, s32 arg, Entity *from) asm("ClayballSpawnOnSignalHandler");
};

extern "C" {
void ClayballResetState(Clayball *e) {
    if (e->indicator) {
        RemoveEntityFromAllLists(g_pGameState, e->indicator);
        e->indicator = 0;
    }
    if (e->target) {
        e->target->Send(EV_CARRIER_GONE, 0, e);
        e->target = 0;
    }
    e->SetEvent((EventFn)&Clayball::OnSpawnSignal);
    SetAnimationTargetFrameIndex(e, e->frame);
    EntitySetRenderFlags(e, 0);
    e->ctx->visible = 0;
}
}
