/*
 * Menu buttons extend Entity's three slots by seven input operations.
 * PAL stores these tables in reverse class order, 80011ED4..8001208B.
 *
 * @symbol __6EntityUisssUc                               InitEntitySprite
 * @symbol __6EntityPUisss                                InitEntityWithSprite
 * @symbol _._6Entity                                     DestroyEntityAndFreeMemory
 * @symbol __8ParticleUiG5PointUcisUc                     InitParticleEntity
 * @symbol __9SpriteRefUi                                 InitSpriteContextWrapper
 * @symbol _vt.12OptionMonkey                             D_800120AC
 * @symbol _vt.9Highlight                                 D_8001208C
 * @symbol _vt.10MenuButton                               D_80012034
 * @symbol _vt.10PageButton                               D_80011FDC
 * @symbol _vt.12SliderButton                             D_80011F84
 * @symbol _vt.12LayoutButton                             D_80011F2C
 * @symbol _vt.15PasswordDisplay                          D_80011ED4
 * @symbol _vt.8MenuLogo                                  D_80011EB4
 * @symbol _vt.11OptionsMenu                              D_80011E94
 * @symbol __12SliderButtonUissP5PointUcPUcP11OptionsMenu InitMenuLevelSelectButton
 * @symbol __12LayoutButtonssPUc                          InitMenuSkullIconButton
 * @symbol __15PasswordDisplayssPUcT3                     InitPasswordDisplayEntity
 * @symbol __8MenuLogo                                    InitMenuLogoEntity
 * @symbol __11OptionsMenuP3PadPUcUc                      InitMenuEntity
 * @symbol _._11OptionsMenu                               OptionsMenuDestroyCallback
 * @symbol _._15PasswordDisplay                           EndingEntityDestroyCallback_2034
 * @symbol _._12LayoutButton                              EndingEntityDestroyCallback_2034_V2
 * @symbol _._12SliderButton                              EndingEntityDestroyCallback_2034_V3
 * @symbol _._10PageButton                                EndingEntityDestroyCallback_2034_V4
 * @symbol _._10MenuButton                                EndingEntityDestroyCallback_2034_V5
 * @symbol _._9Highlight                                  EndingEntityDestroyCallback_208C
 * @symbol _._12OptionMonkey                              EndingEntityDestroyCallback_20AC
 * @const SetupMenuIdleAnimation D_800A6050
 */
#include "menu.hh"
#include "asset_names.hh"
#include "events.hh"
#include "pad.hh"
#include "cues.hh"

extern "C" {
extern "C" u32 monkeySprites asm("D_8009CBDC"), highlightSprites asm("D_8009CBE8"), menuLogoSprites[] asm("D_8009CBF8"), menuSprites[] asm("D_8009CC08");
extern u8 passwordButtons[12] asm("D_8009CB00"), passwordLength asm("D_800A6041"), layout asm("D_800A6042");
/* Defined in this file, so reached through $gp. */
u8 nextDemo asm("D_800A6043") = 0, levelChosen asm("D_800A6045") = 0;
extern "C" u8 stereo asm("D_800A607E"), effectVolume asm("D_800A607F"), musicVolume asm("D_800A6080");
struct TitleButton { s16 x, y; u8 page, p05; };
extern "C" TitleButton pageButtons[] asm("D_8009CB0C");
extern "C" Point musicSteps[] asm("D_8009CB24"), effectSteps[] asm("D_8009CB38"), stereoSteps[] asm("D_800A6048");
}

inline OptionMonkey::OptionMonkey(s16 px, s16 py) : Entity(&monkeySprites, 2000, px, py) {
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
    SetState((TickFn)&OptionMonkey::Idle);
}
inline Highlight::Highlight(s16 px, s16 py) : Entity(&highlightSprites, 2000, px, py) {
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
}
inline MenuButton::MenuButton(s16 px, s16 py) : Entity(SPR_MENU_BUTTON_NAV, 1000, px, py, 0) { AttachCursor(); }
inline PageButton::PageButton(s16 px, s16 py, u8 confirm, u8 cancel) : MenuButton(px, py) { back = cancel; page = confirm; }

void MenuButton::AttachCursor() {
    highlight = new Highlight(x + 0x6A, y + 0xE);
    g_pGameState->Add(highlight);
    active = 0;
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
}

void MenuButton::Select() {
    Highlight *h = highlight;
    active = 1;
    h->SetEvent((EventFn)&Highlight::OnEvent);
    h->SetSprite(SPR_MENU_HIGHLIGHT_ACTIVE, 1);
    h->SetQueued((TickFn)&Highlight::RestAfter);
}

void MenuButton::Deselect() {
    Highlight *h = highlight;
    active = 0;
    h->SetEvent(0);
    h->SetSprite(SPR_MENU_HIGHLIGHT_IDLE, 1);
}

void PageButton::Select() {
    MenuButton::Select();
    ctx->visible = 0;
}

void PageButton::Deselect() {
    MenuButton::Deselect();
    ctx->visible = 1;
}

SliderButton::SliderButton(u32 image, s16 px, s16 py, Point *pts, u8 n, u8 *setting, OptionsMenu *m) : MenuButton(px, py) {
    count = n; points = pts; value = setting; menu = m;
    needle = new Entity(image, 0x7D0, points[*value].x, points[*value].y, 0);
    needle->allocSize = 0x4B0;
    g_pGameState->Add(needle);
}

void SliderButton::Select() {
    MenuButton::Select();
    ctx->visible = 0;
}

void SliderButton::Deselect() {
    MenuButton::Deselect();
    ctx->visible = 1;
}

LayoutButton::LayoutButton(s16 px, s16 py, u8 *setting) : MenuButton(px, py) {
    value = setting;
    picture = new Entity(SPR_MENU_SKULL_ICON, 0x7D0, 0xE8, 0xAC, 0);
    picture->ctx->SetBlend(2);
    picture->allocSize = 0x4B0;
    g_pGameState->Add(picture);
    picture->SetAnimating(0);
    picture->SetFrame(*value);
}

void LayoutButton::Select() {
    MenuButton::Select();
    ctx->visible = 0;
}

void LayoutButton::Deselect() {
    MenuButton::Deselect();
    ctx->visible = 1;
}

PasswordDisplay::PasswordDisplay(s16 x, s16 y, u8 *b, u8 *n) : MenuButton(x, y) {
    buttons = b;
    count = n;
    cursor = new Entity(SPR_OPTION_PASSWORD_CURSOR, 0x7D0, passwordPlaces[*count % 12].x, passwordPlaces[*count % 12].y, 0);
    cursor->ctx->visible = 0;
    g_pGameState->Add(cursor);
    for (u8 i = 0; i < 12; i++) {
        letters[i] = new Entity(SPR_OPTION_PASSWORD_BUTTONS, 0x7D0, passwordPlaces[i].x, passwordPlaces[i].y, 0);
        g_pGameState->Add(letters[i]);
        if (i < *count) letters[i]->SetFrame(buttons[i]);
        else letters[i]->ctx->visible = 0;
        letters[i]->SetAnimating(0);
    }
}

void PasswordDisplay::Select() {
    MenuButton::Select();
    ctx->visible = 0;
    if (*count < 12) cursor->ctx->visible = 1;
}

void PasswordDisplay::Deselect() {
    MenuButton::Deselect();
    ctx->visible = 1;
    cursor->ctx->visible = 0;
}

void PasswordDisplay::Confirm(u8 start) {
    if (start) {
        u8 level = g_pPlayerState->ReadPassword(buttons, *count);
        if (level) {
            g_pGameState->level.SeekLevel(level, 1, 1);
            PlaySoundEffect(FX_PICKUP_CURLY, 0xA0, 0);
            levelChosen = 99;
        } else {
            PlaySoundEffect(FX_BUTTON_BUZZER, 0xA0, 0);
            for (u8 i = 0; i < 12; i++) {
                letters[i]->ctx->visible = 0;
                *count = 0;
                MoveCursor();
                cursor->ctx->visible = 1;
            }
        }
    }
}

void PasswordDisplay::Left() {
    if (*count) {
        --*count;
        letters[*count]->ctx->visible = 0;
        MoveCursor();
        cursor->ctx->visible = 1;
        PlaySoundEffect(FX_UNNAMED_MENU_KEY, 0xA0, 0);
    }
}

void PasswordDisplay::Press(u8 button) {
    if (*count < 12) {
        buttons[*count] = button;
        (letters[*count])->SetFrame(button);
        letters[*count]->ctx->visible = 1;
        ++*count;
        MoveCursor();
        if (*count >= 12) cursor->ctx->visible = 0;
        PlaySoundEffect(FX_UNNAMED_MENU_KEY, 0xA0, 0);
    }
}

MenuLogo::MenuLogo() : Entity(menuLogoSprites, 0x44C, 0x9F, 0xA8) {
    SetEvent((EventFn)&MenuLogo::OnEvent);
    step = 0;
}

s32 MenuLogo::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) {
        if (++step < 3) SetSprite(menuLogoSprites[step], 1);
        else g_pGameState->Send(EV_REMOVE, 0, this);
    }
    return 0;
}

OptionsMenu::OptionsMenu(Pad *p, u8 *levels, u8 n) : Entity(SPR_OBJECT_BALL_COLLECT_ONE, 0x3E8, 0, 0, 1) {
    levelChosen = 0;
    idleFrames = 0;
    ctx->visible = 0;
    count = 0;
    current = 0;
    allocSize = 0x3E8;
    pad = p;
    demos = levels;
    demoCount = n;
    SetTick((TickFn)&OptionsMenu::Tick);
    ApplyControls();
    u8 page = g_pGameState->StageIndex();
    if (page > 4) page = 1;
    switch (page) {
    case 2: Password(); break;
    case 3: Controls(); break;
    case 4: Sound(); break;
    case 1: Title(); break;     /* its own line: the original keeps the 1 in a register */
    default: Title(); break;
    }
    if (count) items[current]->Select();
}

OptionMonkey::~OptionMonkey() { }
Highlight::~Highlight() { }
MenuButton::~MenuButton() { }
PageButton::~PageButton() { }
SliderButton::~SliderButton() { }
LayoutButton::~LayoutButton() { }
PasswordDisplay::~PasswordDisplay() { }
OptionsMenu::~OptionsMenu() {
    u8 page = g_pGameState->StageIndex();
    if (page > 4) page = 1;
    switch (page) {
    case 3: SaveControls(); break;
    case 4: ApplyAudio(); break;
    }
}

inline void OptionsMenu::Add(MenuButton *b) {
    items[count] = b;
    g_pGameState->Add(items[count]);
    count++;
}

static inline bool Exists(SpriteRef &s) { return s.Size().x != 0 && s.Size().y != 0; }

void OptionsMenu::Title() {
    g_pGameState->Add(new Entity(SPR_OPTION_CLOCK_01, 0x7D0, 0xA0, 0xA8, 0));
    g_pGameState->Add(new Entity(SPR_OPTION_GEAR_01, 0x7D0, 0xA0, 0xA8, 0));
    g_pGameState->Add(new Entity(SPR_OPTION_GEAR_02, 0x7D0, 0xA0, 0xA8, 0));
    g_pGameState->Add(new Entity(SPR_OPTION_GEAR_03, 0x7D0, 0xA0, 0xA8, 0));
    g_pGameState->Add(new Entity(SPR_OPTION_SKULL_01, 0x7D0, 0xA0, 0xA8, 0));
    g_pGameState->Add(new OptionMonkey(0xA0, 0xA8));
    for (u8 i = 0; i < 4; i++) Add(new PageButton(pageButtons[i].x, pageButtons[i].y, pageButtons[i].page, 0));
    /* The logo in the middle: the first of three that this disc has. */
    u32 *id = menuSprites;
    sprite.Load(*id);
    while (*id) {
        SpriteRef s(*id);
        if (Exists(s)) break;
        id++;
    }
    if (*id) {
        if (*id == SPR_OPTION_WILLIE_01) {
            g_pGameState->Add(new MenuLogo);
        } else {
            Point pos;
            pos.x = 0x9F;
            pos.y = 0xA8;
            g_pGameState->Add(new Particle(*id, pos, 0, 0x10000, 0x3D4, 0));
        }
    }
}

void OptionsMenu::Password() {
    Add(new PasswordDisplay(0x24, 0x69, passwordButtons, &passwordLength));
    Add(new PageButton(0x20, 0x85, 1, 1));
    current = 1;
}

void OptionsMenu::Controls() {
    Add(new LayoutButton(0x5F, 0x9B, &layout));
    Add(new PageButton(0x59, 0xB7, 1, 1));
    current = 1;
}

void OptionsMenu::Sound() {
    effects = effectVolume;
    music = musicVolume;
    mode = stereo - 1;
    Add(new SliderButton(SPR_OPTION_SOUND_NEEDLE, 0x29, 0x41, stereoSteps, 2, &mode, this));
    Add(new SliderButton(SPR_OPTION_SOUND_NEEDLE, 0x2B, 0x5E, musicSteps, 5, &music, this));
    Add(new SliderButton(SPR_OPTION_SOUND_NEEDLE, 0x29, 0x7F, effectSteps, 5, &effects, this));
    Add(new PageButton(0x29, 0xA2, 1, 1));
    current = 3;
}

void OptionsMenu::Tick() {
    u8 page = g_pGameState->StageIndex();
    if (page > 4) page = 1;
    if (pad->held) idleFrames = 0;
    else if (page == 1 && ++idleFrames > 1800 && demoCount) {
        g_pGameState->level.SeekLevel(demos[nextDemo], 1, 0);
        g_pGameState->nextLevel = 99;
        g_pGameState->demo = 1;
        if (++nextDemo >= demoCount) nextDemo = 0;
    }
    Input();
    Update();
    if (levelChosen) {
        countdown = 20;
        SetTick((TickFn)&OptionsMenu::Countdown);
    }
}

void OptionsMenu::Input() {
    if (!count) return;
    if (pad->pressed & PADLdown) {
        if (current == count - 1) {
            items[current]->Deselect();
            current = 0;
            items[0]->Select();
        } else {
            items[current]->Deselect();
            current++;
            items[current]->Select();
        }
        PlaySoundEffect(FX_MENU_TOGGLE_UP_DOWN, 0xA0, 0);
    } else if (pad->pressed & PADLup) {
        if (current == 0) {
            items[0]->Deselect();
            current = count - 1;
            items[current]->Select();
        } else {
            items[current]->Deselect();
            current--;
            items[current]->Select();
        }
        PlaySoundEffect(FX_MENU_TOGGLE_UP_DOWN, 0xA0, 0);
    }
    if (pad->pressed & PADLleft) {
        items[current]->Left();
        heldFor = 0;
    } else if (pad->held & PADLleft) {
        if (++heldFor > 10) {
            items[current]->Left();
            heldFor = 0;
        }
    } else if (pad->pressed & PADLright) {
        items[current]->Right();
        heldFor = 0;
    } else if (pad->held & PADLright) {
        if (++heldFor > 10) {
            items[current]->Right();
            heldFor = 0;
        }
    }
    if ((pad->pressed & PADRdown) || (pad->pressed & PADstart)) items[current]->Confirm((pad->pressed & PADstart) != 0);
    else if (pad->pressed & PADRup) items[current]->Cancel();
    if (pad->pressed & PADRup) items[current]->Press(2);
    else if (pad->pressed & PADRleft) items[current]->Press(1);
    else if (pad->pressed & PADRright) items[current]->Press(3);
    else if (pad->pressed & PADRdown) items[current]->Press(0);
    else if (pad->pressed & PADL1) items[current]->Press(4);
    else if (pad->pressed & PADL2) items[current]->Press(5);
    else if (pad->pressed & PADR1) items[current]->Press(6);
    else if (pad->pressed & PADR2) items[current]->Press(7);
}
