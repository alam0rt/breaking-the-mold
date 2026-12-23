/*
 * The portal's animation: it lets the player out part way through.
 */
#include "game.hh"
extern "C" void RemoveEntityFromAllLists(GameState *gs, Entity *e);
struct Portal : Entity {
    u8 p100[8]; Entity *glow;               /* 108 */
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("TeleporterPortalEventHandler");
};
s32 Portal::OnEvent(u16 ev, s32 arg, Entity *from) {
    switch (ev) {
    case 2:
        if (glow) {
            RemoveEntityFromAllLists(g_pGameState, glow);
            glow = 0;
        }
        g_pGameState->Send(3, 0, this);
        break;
    case 1:
        if (arg == 0x4A212247 || arg == 0x01A5B0D3) g_pGameState->subject->Send(0x100F, 0, this);
        break;
    }
    return 0;
}
