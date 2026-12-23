/*
 * The option monkey, the highlight beside a button, and the buttons themselves.
 *
 * @symbol __6EntityUisssUc     InitEntitySprite
 * @symbol __6EntityPUisss      InitEntityWithSprite
 * @symbol _vt.12OptionMonkey   D_800120AC
 * @symbol __12OptionMonkeyss   InitMenuCursorEntity
 * @symbol _vt.9Highlight       D_8001208C
 * @symbol __9Highlightss       InitMenuButtonEntity
 * @symbol _vt.10MenuButton     D_80012034
 * @symbol __10MenuButtonUiss   InitMenuButtonWithSpriteId
 * @symbol __10MenuButtonPUiss  InitMenuButtonWithSpritePtr
 * @symbol _vt.10PageButton     D_80011FDC
 * @symbol __10PageButtonssUcUc InitMenuPasswordButton
 * @const SetupMenuIdleAnimation D_800A6050
 */
#include "menu.hh"
#include "asset_names.hh"
#include "events.hh"

extern "C" {
extern u32 highlightSprites[] asm("D_8009CBE8");
extern u32 monkeySprites[] asm("D_8009CBDC");
}
/* Read, and cleared, by the menu loop. This file owns it: it is reached through $gp. */
u8 chosen asm("D_800A6045") = 0;

OptionMonkey::OptionMonkey(s16 px, s16 py) : Entity(monkeySprites, 2000, px, py) {
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
    EntitySetState(this, (TickFn)&OptionMonkey::Idle);
}
void OptionMonkey::Tick() {
    if (timer && --timer == 0) ProcessQueue();
    PlainTick();
}
s32 OptionMonkey::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) ProcessQueue();
    return 0;
}
void OptionMonkey::Idle() {
    timer = (rand() & 0x7F) + 240;
    SetTick((TickFn)&OptionMonkey::Tick);
    SetEvent(0);
    SetEntitySpriteId(this, SPR_OPTION_MONKEY_IDLE, 1);
    SetQueued((TickFn)&OptionMonkey::Screech);
}
void OptionMonkey::Screech() {
    SetTick((TickFn)&OptionMonkey::PlainTick);
    SetEvent((EventFn)&OptionMonkey::OnEvent);
    SetEntitySpriteId(this, SPR_OPTION_MONKEY_SCREECH, 1);
    SetQueued((TickFn)&OptionMonkey::Idle);
}
Highlight::Highlight(s16 px, s16 py) : Entity(highlightSprites, 2000, px, py) {
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
}
s32 Highlight::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) ProcessQueue();
    return 0;
}
extern "C" void SetupMenuButtonAnimation(Highlight *h) {
    h->SetEvent((EventFn)&Highlight::OnEvent);
    SetEntitySpriteId(h, SPR_MENU_HIGHLIGHT_ACTIVE, 1);
    h->SetQueued((TickFn)&Highlight::RestAfter);
}
extern "C" void MenuSetEntityIdle(Highlight *h) {
    h->SetEvent(0);
    SetEntitySpriteId(h, SPR_MENU_HIGHLIGHT_IDLE, 1);
}
void Highlight::RestAfter() {
    SetEvent(0);
    SetEntitySpriteId(this, SPR_MENU_HIGHLIGHT_IDLE_ALT, 1);
}
inline MenuButton::MenuButton(s16 px, s16 py) : Entity((u32)SPR_MENU_BUTTON_NAV, 1000, px, py, 0) { AttachCursor(); }
MenuButton::MenuButton(u32 image, s16 px, s16 py) : Entity(image, 1000, px, py, 0) { AttachCursor(); }
MenuButton::MenuButton(u32 *sprites, s16 px, s16 py) : Entity(sprites, 1000, px, py) { AttachCursor(); }
extern "C" void Menu_PlayConfirmSound(MenuButton *b) {
    PlaySoundEffect(FX_MENU_SELECT, 0xA0, 0);
    chosen = 1;
}
PageButton::PageButton(s16 px, s16 py, u8 confirm, u8 cancel) : MenuButton(px, py) {
    page = confirm;
    back = cancel;
}
extern "C" {
void Menu_PlaySelectSoundIfEnabled(PageButton *b) {
    if (b->page) {
        PlaySoundEffect(FX_MENU_SELECT, 0xA0, 0);
        chosen = b->page;
    }
}
void Menu_PlayConfirmSoundIfEnabled(PageButton *b) {
    if (b->back) {
        PlaySoundEffect(FX_MENU_SELECT, 0xA0, 0);
        chosen = 1;
    }
}
void func_80075B7C(void) { }
void Menu_IncrementSelection(SliderButton *b) {
    if (*b->value < b->count - 1) {
        ++*b->value;
        b->menu->ApplyAudio();
        PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
    }
    b->PlaceNeedle();
}
void Menu_DecrementAndPlaySound(SliderButton *b) {
    if (*b->value) {
        --*b->value;
        b->menu->ApplyAudio();
        PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
    }
    b->PlaceNeedle();
}
void func_80075F24(void) { }
void Menu_CycleOptionAndPlaySound(ColourButton *b) {
    if (*b->value < 4) ++*b->value;
    else *b->value = 0;
    SetAnimationFrameIndex(b->picture, *b->value);
    PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
}
void Menu_DecrementCounter(ColourButton *b) {
    if (*b->value) --*b->value;
    else *b->value = 4;
    SetAnimationFrameIndex(b->picture, *b->value);
    PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
}
}
