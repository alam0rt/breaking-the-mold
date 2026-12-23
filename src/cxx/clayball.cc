#include "game.hh"
#include "events.hh"
#include "platform.hh"



void SwitchedPlatform::Hide() {
    if (beam) {
        g_pGameState->Remove(beam);
        beam = 0;
    }
    if (rider) {
        rider->Send(EV_CARRIER_GONE, 0, this);
        rider = 0;
    }
    SetEvent((EventFn)&SwitchedPlatform::OnHiddenEvent);
    SetAnimationTargetFrameIndex(this, frame);
    EntitySetRenderFlags(this, 0);
    ctx->visible = 0;
}
