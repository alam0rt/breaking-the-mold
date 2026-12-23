#ifndef CXX_MENU_HH
#define CXX_MENU_HH
#include "game.hh"

extern "C" Point passwordPlaces[] asm("D_8009CB4C");
/* An option monkey on the title page; it fidgets every few seconds. */
struct OptionMonkey : Entity {
    u16 timer;                              /* 100 */
    OptionMonkey(s16 px, s16 py);
    void Tick() asm("TimerEntityTick");
    void PlainTick() asm("EntityUpdateCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("MenuEntityCallback");
    void Idle() asm("SetupMenuIdleAnimation");
    void Screech() asm("InitRunnLevelEntity");
};
/* The arrow beside the button that is selected. */
struct Highlight : Entity {
    Highlight(s16 px, s16 py);
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("MenuButtonCallback");
    void Point() asm("SetupMenuButtonAnimation");
    void Rest() asm("MenuSetEntityIdle");
    void RestAfter() asm("MenuSetEntityIdle2");
};
/* A button, and what the pad does to it while it is selected. */
struct MenuButton : Entity {
    Highlight *highlight; u8 active, p105[3]; /* 100, 104 */
    MenuButton(u32 image, s16 px, s16 py);
    MenuButton(u32 *images, s16 px, s16 py);
    void AttachCursor() asm("AttachCursorToButton");
    virtual void Select() asm("MenuActivateButton"); /* vtable +20 */
    virtual void Deselect() asm("MenuDeactivateButton");
    virtual void Confirm(u8 start) { }
    virtual void Cancel() asm("Menu_PlayConfirmSound");
    virtual void Right() { }
    virtual void Left() { }
    virtual void Press(u8 button) { }       /* +50 */
    Highlight *Cursor() { return highlight; }
};
/* Leads to another page. */
struct PageButton : MenuButton {
    u8 page, back;                          /* 108: 0 = it does nothing */
    PageButton(s16 px, s16 py, u8 confirm, u8 cancel);
    void Select() asm("MenuActivateButtonWithReset");
    void Deselect() asm("PageButton_Deselect");
    void Confirm(u8 start) asm("Menu_PlaySelectSoundIfEnabled");
    void Cancel() asm("Menu_PlayConfirmSoundIfEnabled");
};
/* An audio setting: a needle that moves along a row of points. */
struct SliderButton : MenuButton {
    Point *points; u8 count; u8 *value;     /* 108, 10C, 110 */
    Entity *needle; struct OptionsMenu *menu; /* 114, 118 */
    SliderButton(u32 image, s16 px, s16 py, Point *pts, u8 n, u8 *setting, OptionsMenu *m);
    void Select() asm("MenuActivateLevelSelectButton");
    void Deselect() asm("MenuDeactivateLevelSelectButton");
    void Confirm(u8 start) asm("SliderButton_Confirm");
    void Right() asm("Menu_IncrementSelection");
    void Left() asm("Menu_DecrementAndPlaySound");
};
/* The button layout: a picture of one of five. */
struct LayoutButton : MenuButton {
    u8 *value; Entity *picture;             /* 108, 10C */
    LayoutButton(s16 px, s16 py, u8 *setting);
    void Select() asm("MenuActivateSkullIconButton");
    void Deselect() asm("MenuDeactivateSkullIconButton");
    void Confirm(u8 start) asm("LayoutButton_Confirm");
    void Right() asm("Menu_CycleOptionAndPlaySound");
    void Left() asm("Menu_DecrementCounter");
};
/* Enters a password with eight buttons. */
struct PasswordDisplay : MenuButton {
    Entity *letters[12], *cursor;           /* 108, 138 */
    u8 *count, *buttons;                    /* 13C, 140 */
    PasswordDisplay(s16 px, s16 py, u8 *b, u8 *n);
    void Select() asm("PasswordDigitSelectActive");
    void Deselect() asm("PasswordDigitSelectInactive");
    void Confirm(u8 start) asm("PasswordSubmitEventHandler");
    void Cancel() { }
    void Left() asm("PasswordBackspaceHandler");
    void Press(u8 button) asm("PasswordDigitInputHandler");
};
/* The logo's animation, in three parts. */
struct MenuLogo : Entity {
    u8 step;                                /* 100 */
    MenuLogo();
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("MenuLogoAnimEventHandler");
};
struct OptionsMenu : Entity {
    Pad *pad;                               /* 100 */
    MenuButton *items[10];                  /* 104 */
    u8 count, current, effects, music, mode, heldFor; /* 12C */
    u8 *demos; u8 demoCount;                /* 134, 138 */
    u16 idleFrames, countdown;              /* 13A, 13C */

    OptionsMenu(Pad *p, u8 *levels, u8 n);
    ~OptionsMenu();
    void Title() asm("InitMenuStage1");
    void Password() asm("InitMenuStage2");
    void Controls() asm("InitMenuStage3");
    void Sound() asm("InitMenuStage4");
    void SaveControls() asm("OptionsMenu_SaveControls");
    void ApplyAudio() asm("ApplyAudioSettings");
    void ApplyControls() asm("OptionsMenu_ApplyControls");
    void SetInput(Pad *p) { pad = p; }
    Pad *GetInput() { return pad; }
    void Tick() asm("MenuTickCallback");
    void Countdown() asm("DemoCountdownCallback");
    void Input() asm("MenuInputHandler");
};
#endif
