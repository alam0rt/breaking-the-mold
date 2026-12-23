/*
 * The portal's animation: it lets the player out part way through.
 */
#include "player.hh"
#include "asset_names.hh"
#include "events.hh"
#include "object.hh"
#include "cues.hh"
s32 TeleporterOut::OnBurstEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case EV_ANIM_END:
        if (glow) {
            g_pGameState->Remove(glow);
            glow = 0;
        }
        g_pGameState->Send(EV_REMOVE, 0, this);
        break;
    case EV_ANIM_CUE:
        if (arg == CUE_IN_BALL || arg == FX_OBJECT_BALL_BURST) g_pGameState->subject->Send(EV_APPEAR, 0, this);
        break;
    }
    return 0;
}
