/*
 * @symbol _._6Entity       DestroyEntityAndFreeMemory
 * @symbol _vt.11OptionsMenu D_80011E94
 * @symbol _._11OptionsMenu  OptionsMenuDestroyCallback
 */
#include "game.hh"

struct OptionsMenu : Entity {
    void SaveBackgroundColour() asm("UpdateBackgroundColorWrapper");
    void SaveAudio() asm("ApplyAudioSettings");
    ~OptionsMenu();
};

OptionsMenu::~OptionsMenu() {
    u8 page = g_pGameState->StageIndex();
    if (page > 4) page = 1;
    switch (page) {
    case 3: SaveBackgroundColour(); break;
    case 4: SaveAudio(); break;
    }
}

struct MenuLogo : Entity { u8 step; };      /* 100 */
extern "C" u32 D_8009CBF8[];                /* sprites, one per step */

extern "C" {
s32 MenuLogoAnimEventHandler(MenuLogo *e, u16 ev, s32 arg, Entity *from) {
    if (ev == 2) {
        if (++e->step < 3) SetEntitySpriteId(e, D_8009CBF8[e->step], 1);
        else g_pGameState->Send(3, 0, e);
    }
    return 0;
}
}
