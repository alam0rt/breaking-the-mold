#ifndef CXX_MENU_HH
#define CXX_MENU_HH
#include "game.hh"

struct MenuButton;
struct OptionsMenu : Entity {
    Pad *pad;                               /* 100 */
    MenuButton *items[10];                  /* 104 */
    u8 count, current, effects, music, mode, heldFor; /* 12C */
    u8 *demos; u8 demoCount;                /* 134, 138 */
    u16 idleFrames, countdown;              /* 13A, 13C */

    OptionsMenu(Pad *p, u8 *levels, u8 n);
    ~OptionsMenu();
    void Add(MenuButton *b);
    void Title() asm("InitMenuStage1");
    void Password() asm("InitMenuStage2");
    void SoundMode() asm("InitMenuStage3");
    void Options() asm("InitMenuStage4");
    void SaveBackgroundColour() asm("UpdateBackgroundColorWrapper");
    void SaveAudio() asm("ApplyAudioSettings");
    void UpdateBackground() asm("UpdateBackgroundColor");
    void Tick() asm("MenuTickCallback");
    void Countdown() asm("DemoCountdownCallback");
    void Input() asm("MenuInputHandler");
};
#endif
