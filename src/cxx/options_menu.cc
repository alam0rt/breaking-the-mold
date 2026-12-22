/*
 * Opening the options menu on the right page.
 *
 * @symbol __6EntityUisssUc       InitEntitySprite
 * @symbol __11OptionsMenuP3PadPUcUc InitMenuEntity
 * @symbol _vt.11OptionsMenu D_80011E94
 */
#include "game.hh"
struct MenuItem : EntityBase { virtual ~MenuItem(); virtual void Slot2(); virtual void Slot3(); virtual void Select(); };
u8 chosen asm("D_800A6045") = 0;
struct OptionsMenu : Entity {
    Pad *pad; MenuItem *items[10]; u8 count, current, p12E[6]; u8 *demos; u8 demoCount, p139; u16 idle; /* 100 .. 13A */
    void Tick() asm("MenuTickCallback");
    void SaveColour() asm("UpdateBackgroundColor");
    void Title() asm("InitMenuStage1");
    void Password() asm("InitMenuStage2");
    void SoundMode() asm("InitMenuStage3");
    void Options() asm("InitMenuStage4");
    OptionsMenu(Pad *p, u8 *d, u8 n);
    ~OptionsMenu();
};
OptionsMenu::OptionsMenu(Pad *p, u8 *d, u8 n) : Entity(0xB8700CA1, 1000, 0, 0, 1) {
    chosen = 0;
    idle = 0;
    ctx->visible = 0;
    count = 0;
    current = 0;
    allocSize = 1000;
    pad = p;
    demos = d;
    demoCount = n;
    SetTick((TickFn)&OptionsMenu::Tick);
    SaveColour();
    u8 page = g_pGameState->StageIndex();
    if (page > 4) page = 1;
    switch (page) {
    case 2: Password(); break;
    case 3: SoundMode(); break;
    case 4: Options(); break;
    case 1: Title(); break;
    default: Title(); break;
    }
    if (count) items[current]->Select();
}
