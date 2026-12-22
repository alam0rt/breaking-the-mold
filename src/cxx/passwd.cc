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
