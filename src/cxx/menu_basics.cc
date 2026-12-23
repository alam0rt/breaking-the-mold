/*
 * The option monkey, the highlight beside a button, and the buttons themselves.
 *
 * @symbol __6EntityUisssUc          InitEntitySprite
 * @symbol __6EntityPUisss           InitEntityWithSprite
 * @symbol _vt.6Monkey               D_800120AC
 * @symbol __6Monkeyss               InitMenuCursorEntity
 * @symbol _vt.9Highlight            D_8001208C
 * @symbol __9Highlightss            InitMenuButtonEntity
 * @symbol _vt.10MenuButton          D_80012034
 * @symbol __10MenuButtonUiss        InitMenuButtonWithSpriteId
 * @symbol __10MenuButtonPUiss       InitMenuButtonWithSpritePtr
 * @symbol _vt.14PasswordButton      D_80011FDC
 * @symbol __14PasswordButtonssUcUc  InitMenuPasswordButton
 * @const SetupMenuIdleAnimation D_800A6050
 */
#include "game.hh"
#include "asset_names.hh"

extern "C" {
extern u32 highlightSprites[] asm("D_8009CBE8");
extern u32 monkeySprites[] asm("D_8009CBDC");
s32 PlaySoundEffect(u32 id, s32 pan, s32 flag);
void ApplyAudioSettings(void *settings);
}
/* Read, and cleared, by the menu loop. This file owns it: it is reached through $gp. */
u8 chosen asm("D_800A6045") = 0;

struct MenuSprite : Entity {
    s16 WorldX(s16 v) asm("GetWorldPositionX");
    s16 WorldY(s16 v) asm("GetWorldPositionY");
    MenuSprite(u32 *sprites, s16 z, s16 px, s16 py) : Entity(sprites, z, px, py) { }
    MenuSprite(u32 image, s16 z, s16 px, s16 py) : Entity(image, z, px, py, 0) { }
};
/* Fidgets every few seconds. */
struct Monkey : MenuSprite {
    u16 timer;                              /* 100 */
    void Tick() asm("TimerEntityTick");
    void PlainTick() asm("EntityUpdateCallback");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("MenuEntityCallback");
    void Idle() asm("SetupMenuIdleAnimation");
    void Screech() asm("InitRunnLevelEntity");
    Monkey(s16 px, s16 py);
};
struct Highlight : MenuSprite {
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("MenuButtonCallback");
    void Dance() asm("MenuSetEntityIdle2");
    Highlight(s16 px, s16 py);
};
struct MenuButton : MenuSprite {
    Highlight *highlight;                   /* 100 */
    u8 active, p105[3];
    MenuButton(u32 image, s16 px, s16 py);
    MenuButton(u32 *sprites, s16 px, s16 py);
    MenuButton(s16 px, s16 py) : MenuSprite((u32)SPR_MENU_BUTTON_NAV, 1000, px, py) { AttachCursor(); }
    void AttachCursor() asm("AttachCursorToButton");
};
struct PasswordButton : MenuButton {
    u8 selects, confirms;                   /* 108 */
    PasswordButton(s16 px, s16 py, u8 select, u8 confirm);
};
struct SliderButton : MenuButton {
    Point *points;                          /* 108 */
    u8 count;                               /* 10C */
    u8 *value;                              /* 110 */
    Entity *marker;                         /* 114 */
    void *settings;                         /* 118 */
    void PutKnob() {
        marker->x = points[*value].x;
        marker->y = points[*value].y;
    }
};
struct PictureButton : MenuButton {
    u8 *value;                              /* 108 */
    Entity *picture;                        /* 10C */
};

Monkey::Monkey(s16 px, s16 py) : MenuSprite(monkeySprites, 2000, px, py) {
    SetXform((CoordFn)&Monkey::WorldX);
    SetYform((CoordFn)&Monkey::WorldY);
    EntitySetState(this, (TickFn)&Monkey::Idle);
}
extern "C" {
void TimerEntityTick(Monkey *m) {
    if (m->timer && --m->timer == 0) EntityProcessCallbackQueue(m);
    EntityUpdateCallback(m);
}
s32 MenuEntityCallback(Monkey *m, u16 ev) {
    if (ev == 2) EntityProcessCallbackQueue(m);
    return 0;
}
void SetupMenuIdleAnimation(Monkey *m) {
    m->timer = (rand() & 0x7F) + 240;
    m->SetTick((TickFn)&Monkey::Tick);
    m->SetEvent(0);
    SetEntitySpriteId(m, SPR_OPTION_MONKEY_IDLE, 1);
    m->SetQueued((TickFn)&Monkey::Screech);
}
void InitRunnLevelEntity(Monkey *m) {
    m->SetTick((TickFn)&Monkey::PlainTick);
    m->SetEvent((EventFn)&Monkey::OnEvent);
    SetEntitySpriteId(m, SPR_OPTION_MONKEY_SCREECH, 1);
    m->SetQueued((TickFn)&Monkey::Idle);
}
}
Highlight::Highlight(s16 px, s16 py) : MenuSprite(highlightSprites, 2000, px, py) {
    SetXform((CoordFn)&Highlight::WorldX);
    SetYform((CoordFn)&Highlight::WorldY);
}
extern "C" {
s32 MenuButtonCallback(Highlight *h, u16 ev) {
    if (ev == 2) EntityProcessCallbackQueue(h);
    return 0;
}
void SetupMenuButtonAnimation(Highlight *h) {
    h->SetEvent((EventFn)&Highlight::OnEvent);
    SetEntitySpriteId(h, SPR_MENU_HIGHLIGHT_ACTIVE, 1);
    h->SetQueued((TickFn)&Highlight::Dance);
}
void MenuSetEntityIdle(Highlight *h) {
    h->SetEvent(0);
    SetEntitySpriteId(h, SPR_MENU_HIGHLIGHT_IDLE, 1);
}
void MenuSetEntityIdle2(Highlight *h) {
    h->SetEvent(0);
    SetEntitySpriteId(h, SPR_MENU_HIGHLIGHT_IDLE_ALT, 1);
}
}
MenuButton::MenuButton(u32 image, s16 px, s16 py) : MenuSprite(image, 1000, px, py) { AttachCursor(); }
MenuButton::MenuButton(u32 *sprites, s16 px, s16 py) : MenuSprite(sprites, 1000, px, py) { AttachCursor(); }
extern "C" void Menu_PlayConfirmSound(MenuButton *b) {
    PlaySoundEffect(FX_MENU_SELECT, 0xA0, 0);
    chosen = 1;
}
PasswordButton::PasswordButton(s16 px, s16 py, u8 select, u8 confirm) : MenuButton(px, py) {
    selects = select;
    confirms = confirm;
}
extern "C" {
void Menu_PlaySelectSoundIfEnabled(PasswordButton *b) {
    if (b->selects) {
        PlaySoundEffect(FX_MENU_SELECT, 0xA0, 0);
        chosen = b->selects;
    }
}
void Menu_PlayConfirmSoundIfEnabled(PasswordButton *b) {
    if (b->confirms) {
        PlaySoundEffect(FX_MENU_SELECT, 0xA0, 0);
        chosen = 1;
    }
}
void func_80075B7C(void) { }
void Menu_IncrementSelection(SliderButton *b) {
    if (*b->value < b->count - 1) {
        ++*b->value;
        ApplyAudioSettings(b->settings);
        PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
    }
    b->PutKnob();
}
void Menu_DecrementAndPlaySound(SliderButton *b) {
    if (*b->value) {
        --*b->value;
        ApplyAudioSettings(b->settings);
        PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
    }
    b->PutKnob();
}
void func_80075F24(void) { }
void Menu_CycleOptionAndPlaySound(PictureButton *b) {
    if (*b->value < 4) ++*b->value;
    else *b->value = 0;
    SetAnimationFrameIndex(b->picture, *b->value);
    PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
}
void Menu_DecrementCounter(PictureButton *b) {
    if (*b->value) --*b->value;
    else *b->value = 4;
    SetAnimationFrameIndex(b->picture, *b->value);
    PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
}
}
