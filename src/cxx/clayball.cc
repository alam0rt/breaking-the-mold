#include "game.hh"
#include "events.hh"
#include "platform.hh"



extern "C" {
void ClayballResetState(SwitchedPlatform *e) {
    if (e->beam) {
        RemoveEntityFromAllLists(g_pGameState, e->beam);
        e->beam = 0;
    }
    if (e->rider) {
        e->rider->Send(EV_CARRIER_GONE, 0, e);
        e->rider = 0;
    }
    e->SetEvent((EventFn)&SwitchedPlatform::OnHiddenEvent);
    SetAnimationTargetFrameIndex(e, e->frame);
    EntitySetRenderFlags(e, 0);
    e->ctx->visible = 0;
}
}
