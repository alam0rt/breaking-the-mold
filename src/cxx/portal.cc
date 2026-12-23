/*
 * The portal's animation: it lets the player out part way through.
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
extern "C" void RemoveEntityFromAllLists(GameState *gs, Entity *e);
struct Portal : Entity {
    u8 p100[8]; Entity *glow;               /* 108 */
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("TeleporterPortalEventHandler");
};
s32 Portal::OnEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case EV_ANIM_END:
        if (glow) {
            RemoveEntityFromAllLists(g_pGameState, glow);
            glow = 0;
        }
        g_pGameState->Send(EV_GAME, 0, this);
        break;
    case EV_ANIM_CUE:
        if (arg == 0x4A212247 || arg == FX_OBJECT_BALL_BURST) g_pGameState->subject->Send(EV_APPEAR, 0, this);
        break;
    }
    return 0;
}
