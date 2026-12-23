/*
 * The menus: title, password entry, options, results and the ending.
 */
#include "menu.hh"
#include "asset_names.hh"
#include "cues.hh"
#include "effects.hh"
#include "results.hh"

/* The password being entered, and what the options menu leaves behind. */
u8 passwordButtons[12] asm("D_8009CB00") = { 0 };
u8 passwordLength asm("D_800A6041") = 0, layout asm("D_800A6042") = 0;
u8 nextDemo asm("D_800A6043") = 0, unused6044 asm("D_800A6044") = 0, levelChosen asm("D_800A6045") = 0;

/* Where things go on the menu's pages. */
struct TitleButton { s16 x, y; u8 page, p05; };
TitleButton pageButtons[4] asm("D_8009CB0C") = { { 44, 99, 98 }, { 39, 126, 3 }, { 40, 154, 4 }, { 34, 184, 2 } };
Point musicSteps[5] asm("D_8009CB24") = { { 196, 107 }, { 212, 107 }, { 228, 107 }, { 244, 107 }, { 260, 107 } };
Point effectSteps[5] asm("D_8009CB38") = { { 192, 138 }, { 209, 138 }, { 227, 138 }, { 244, 138 }, { 262, 138 } };
Point stereoSteps[2] asm("D_800A6048") = { { 194, 76 }, { 264, 76 } };
Point passwordPlaces[12] asm("D_8009CB4C") = {
    { 178, 118 }, { 196, 117 }, { 213, 117 }, { 231, 117 }, { 248, 118 }, { 267, 118 },
    { 179, 148 }, { 196, 147 }, { 214, 147 }, { 231, 147 }, { 249, 149 }, { 267, 148 },
};
/* The same twelve letters on the results screen. */
Point letterPlaces[12] asm("D_8009CB7C") = {
    { 192, 70 }, { 209, 70 }, { 227, 69 }, { 245, 69 }, { 262, 70 }, { 280, 71 },
    { 192, 101 }, { 210, 101 }, { 228, 101 }, { 244, 100 }, { 263, 102 }, { 281, 102 },
};
/* The five button layouts to choose from. */
struct Layout { u8 run, jump, shoot; };
Layout layouts[5] asm("D_8009CBAC") = {
    { PADRleft, PADRdown, PADRright }, { PADRup, PADRright, PADRleft }, { PADRdown, PADRleft, PADRright },
    { PADRright, PADRup, PADRleft }, { PADRright, PADRdown, PADRleft },
};
/* How far the results screen slides each frame. */
u8 fadeSteps[32] asm("D_8009CBBC") = {
    1, 1, 1, 2, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 4, 2, 1, 1, 1,
};
u32 monkeySprites[] asm("D_8009CBDC") = { SPR_OPTION_MONKEY_IDLE, SPR_OPTION_MONKEY_SCREECH, 0 };
u32 highlightSprites[] asm("D_8009CBE8") = { SPR_MENU_HIGHLIGHT_IDLE, SPR_MENU_HIGHLIGHT_ACTIVE, SPR_MENU_HIGHLIGHT_IDLE_ALT, 0 };
u32 menuLogoSprites[] asm("D_8009CBF8") = { SPR_OPTION_WILLIE_01, SPR_OPTION_WILLIE_02, SPR_OPTION_WILLIE_03, 0 };
u32 menuSprites[] asm("D_8009CC08") = { SPR_OPTION_KLAY_01, SPR_OPTION_WILLIE_01, SPR_OPTION_KLAY_02, 0 };

/* The original assembler never took an address from $gp; ours does, for what is
   defined in this file. These are second names for the same places. */
#ifdef TARGET_PC
#define passwordLengthCell passwordLength
#define layoutCell layout
#define stereoStepsCell stereoSteps
#else
extern u8 passwordLengthCell, layoutCell;
extern Point stereoStepsCell[];
extern char secondEnding[];
#endif
extern u8 levelChosen asm("D_800A6045");
extern "C" {
extern "C" u8 stereo asm("D_800A607E");
extern "C" u8 effectVolume asm("D_800A607F");
extern "C" u8 musicVolume asm("D_800A6080");
}

extern "C" void SetReverbLevel(u8 level);
extern "C" void SetAudioVolume(u8 level);
extern "C" void SetStereoMode(u8 mode);

OptionMonkey::OptionMonkey(s16 px, s16 py) : Entity(monkeySprites, 2000, px, py) {
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
    SetState((TickFn)&OptionMonkey::Idle);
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
    SetSprite(SPR_OPTION_MONKEY_IDLE, 1);
    SetQueued((TickFn)&OptionMonkey::Screech);
}
void OptionMonkey::Screech() {
    SetTick((TickFn)&OptionMonkey::PlainTick);
    SetEvent((EventFn)&OptionMonkey::OnEvent);
    SetSprite(SPR_OPTION_MONKEY_SCREECH, 1);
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
void Highlight::Point() {
    SetEvent((EventFn)&Highlight::OnEvent);
    SetSprite(SPR_MENU_HIGHLIGHT_ACTIVE, 1);
    SetQueued((TickFn)&Highlight::RestAfter);
}
void Highlight::Rest() {
    SetEvent(0);
    SetSprite(SPR_MENU_HIGHLIGHT_IDLE, 1);
}
void Highlight::RestAfter() {
    SetEvent(0);
    SetSprite(SPR_MENU_HIGHLIGHT_IDLE_ALT, 1);
}
MenuButton::MenuButton(u32 image, s16 px, s16 py) : Entity(image, 1000, px, py, 0) { AttachCursor(); }
MenuButton::MenuButton(u32 *sprites, s16 px, s16 py) : Entity(sprites, 1000, px, py) { AttachCursor(); }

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
void MenuButton::Cancel() {
    PlaySoundEffect(FX_MENU_SELECT, 0xA0, 0);
    levelChosen = 1;
}
PageButton::PageButton(s16 px, s16 py, u8 confirm, u8 cancel) : MenuButton(SPR_MENU_BUTTON_NAV, px, py) {
    back = cancel;
    page = confirm;
}

void PageButton::Select() {
    MenuButton::Select();
    ctx->visible = 0;
}

void PageButton::Deselect() {
    MenuButton::Deselect();
    ctx->visible = 1;
}
void PageButton::Confirm(u8 start) {
    if (page) {
        PlaySoundEffect(FX_MENU_SELECT, 0xA0, 0);
        levelChosen = page;
    }
}
void PageButton::Cancel() {
    if (back) {
        PlaySoundEffect(FX_MENU_SELECT, 0xA0, 0);
        levelChosen = 1;
    }
}

SliderButton::SliderButton(u32 image, s16 px, s16 py, Point *pts, u8 n, u8 *setting, OptionsMenu *m) : MenuButton(SPR_MENU_BUTTON_NAV, px, py) {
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
void SliderButton::Confirm(u8 start) { }
static inline void PlaceNeedle(SliderButton *const slider) {
    slider->needle->x = slider->points[*slider->value].x;
    slider->needle->y = slider->points[*slider->value].y;
}
void SliderButton::Right() {
    if (*value < count - 1) {
        ++*value;
        menu->ApplyAudio();
        PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
    }
    PlaceNeedle(this);
}
void SliderButton::Left() {
    if (*value) {
        --*value;
        menu->ApplyAudio();
        PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
    }
    PlaceNeedle(this);
}

LayoutButton::LayoutButton(s16 px, s16 py, u8 *setting) : MenuButton(SPR_MENU_BUTTON_NAV, px, py) {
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
void LayoutButton::Confirm(u8 start) { }
void LayoutButton::Right() {
    if (*value < 4) ++*value;
    else *value = 0;
    picture->SetFrame(*value);
    PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
}
void LayoutButton::Left() {
    if (*value) --*value;
    else *value = 4;
    picture->SetFrame(*value);
    PlaySoundEffect(FX_MENU_CYCLE, 0xA0, 0);
}

PasswordDisplay::PasswordDisplay(s16 x, s16 y, u8 *b, u8 *n) : MenuButton(SPR_MENU_BUTTON_NAV, x, y) {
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

static inline void MoveCursor(PasswordDisplay *const display) {
    display->cursor->x = passwordPlaces[(u8)(*display->count % 12)].x;
    display->cursor->y = passwordPlaces[(u8)(*display->count % 12)].y;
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
                MoveCursor(this);
                cursor->ctx->visible = 1;
            }
        }
    }
}

void PasswordDisplay::Left() {
    if (*count) {
        --*count;
        letters[*count]->ctx->visible = 0;
        MoveCursor(this);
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
        MoveCursor(this);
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

OptionsMenu::~OptionsMenu() {
    u8 page = g_pGameState->StageIndex();
    if (page > 4) page = 1;
    switch (page) {
    case 3: SaveControls(); break;
    case 4: ApplyAudio(); break;
    }
}

static inline bool Exists(SpriteRef &s) { return s.Size().x != 0 && s.Size().y != 0; }

static inline void AddItem(OptionsMenu *const menu, MenuButton *b) {
    menu->items[menu->count] = b;
    g_pGameState->Add(menu->items[menu->count]);
    menu->count++;
}

void OptionsMenu::Title() {
    g_pGameState->Add(new Entity(SPR_OPTION_CLOCK_01, 0x7D0, 0xA0, 0xA8, 0));
    g_pGameState->Add(new Entity(SPR_OPTION_GEAR_01, 0x7D0, 0xA0, 0xA8, 0));
    g_pGameState->Add(new Entity(SPR_OPTION_GEAR_02, 0x7D0, 0xA0, 0xA8, 0));
    g_pGameState->Add(new Entity(SPR_OPTION_GEAR_03, 0x7D0, 0xA0, 0xA8, 0));
    g_pGameState->Add(new Entity(SPR_OPTION_SKULL_01, 0x7D0, 0xA0, 0xA8, 0));
    g_pGameState->Add(new OptionMonkey(0xA0, 0xA8));
    for (u8 i = 0; i < 4; i++) AddItem(this, new PageButton(pageButtons[i].x, pageButtons[i].y, pageButtons[i].page, 0));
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
    AddItem(this, new PasswordDisplay(0x24, 0x69, passwordButtons, &passwordLengthCell));
    AddItem(this, new PageButton(0x20, 0x85, 1, 1));
    current = 1;
}

void OptionsMenu::Controls() {
    AddItem(this, new LayoutButton(0x5F, 0x9B, &layoutCell));
    AddItem(this, new PageButton(0x59, 0xB7, 1, 1));
    current = 1;
}

void OptionsMenu::Sound() {
    effects = effectVolume;
    music = musicVolume;
    mode = stereo - 1;
    AddItem(this, new SliderButton(SPR_OPTION_SOUND_NEEDLE, 0x29, 0x41, stereoStepsCell, 2, &mode, this));
    AddItem(this, new SliderButton(SPR_OPTION_SOUND_NEEDLE, 0x2B, 0x5E, musicSteps, 5, &music, this));
    AddItem(this, new SliderButton(SPR_OPTION_SOUND_NEEDLE, 0x29, 0x7F, effectSteps, 5, &effects, this));
    AddItem(this, new PageButton(0x29, 0xA2, 1, 1));
    current = 3;
}

void OptionsMenu::ApplyAudio() {
    SetReverbLevel(effects);
    SetAudioVolume(music);
    SetStereoMode(mode + 1);
}
void OptionsMenu::SaveControls() { ApplyControls(); }
void OptionsMenu::ApplyControls() {
    runButton = layouts[layout].run;
    jumpButton = layouts[layout].jump;
    shootButton = layouts[layout].shoot;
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
/* The demo starts when nobody has touched the pad for a while. */
void OptionsMenu::Countdown() {
    if (--countdown == 0) g_pGameState->nextLevel = levelChosen;
    Update();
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

ResultDigit::ResultDigit(u16 *counter, u16 unit, s16 x, s16 y, u8 zero) : Entity(SPR_UNNAMED_RESULT_DIGITS, 2000, x, y, 0) {
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
    ctx->SetBlend(2);
    SetTick((TickFn)&ResultDigit::Tick);
    value = counter;
    place = unit;
    showZero = zero;
}

void ResultDigit::Tick() {
    u16 n = *value;
    if (place) n = n / place;
    SetFrame(n % 10);
    if ((!*value && !showZero) || *value < place) ctx->visible = 0;
    else ctx->visible = 1;
    Update();
}

ResultsScreen::ResultsScreen(Pad *p, u8 last) : Entity(SPR_OPTION_PASSWORD_BUTTONS, 1000, 160, 120, 0) {
    delay = 300;
    sound = -1;
    ending = last;
    ctx->visible = 0;
    done = 0;
    step = 0;
    allocSize = 1000;
    pad = p;
    secretPoints = g_pPlayerState->secretsFound;
    secretsFound = g_pPlayerState->secretsFound;
    secrets = g_pPlayerState->secrets;
    g_pGameState->Add(new ResultDigit(&secretPoints, 0, 150, 60, 0));
    g_pGameState->Add(new ResultDigit(&secretPoints, 10, 140, 60, 0));
    g_pGameState->Add(new ResultDigit(&secretsFound, 0, 42, 60, 1));
    g_pGameState->Add(new ResultDigit(&secretsFound, 10, 34, 60, 0));
    g_pGameState->Add(new ResultDigit(&secrets, 0, 75, 60, 1));
    g_pGameState->Add(new ResultDigit(&secrets, 10, 67, 60, 0));
    levelPoints = g_pPlayerState->levelsDone;
    levelsDone = g_pPlayerState->levelsDone;
    levels = 17;
    g_pGameState->Add(new ResultDigit(&levelPoints, 0, 150, 80, 0));
    g_pGameState->Add(new ResultDigit(&levelPoints, 10, 140, 80, 0));
    g_pGameState->Add(new ResultDigit(&levelsDone, 0, 42, 80, 1));
    g_pGameState->Add(new ResultDigit(&levelsDone, 10, 34, 80, 0));
    g_pGameState->Add(new ResultDigit(&levels, 0, 75, 80, 0));
    g_pGameState->Add(new ResultDigit(&levels, 10, 67, 80, 0));
    lifePoints = g_pPlayerState->lives;
    g_pGameState->Add(new ResultDigit(&lifePoints, 0, 150, 100, 0));
    g_pGameState->Add(new ResultDigit(&lifePoints, 10, 140, 100, 0));
    total = g_pPlayerState->total;
    newTotal = g_pPlayerState->total + secretPoints + lifePoints + levelPoints;
    if (!ending) g_pPlayerState->total = newTotal;
    g_pGameState->Add(new ResultDigit(&total, 0, 150, 120, 0));
    g_pGameState->Add(new ResultDigit(&total, 10, 140, 120, 0));
    g_pGameState->Add(new ResultDigit(&total, 100, 130, 120, 0));
    g_pGameState->Add(new ResultDigit(&total, 1000, 120, 120, 0));
    if (!ending) {
        u8 code[12];
        g_pPlayerState->MakePassword(code, &letterCount);
        lettersShown = 0;
        for (u8 i = 0; i < 12; i++) {
            letters[i] = new Entity(SPR_OPTION_PASSWORD_BUTTONS, 2000, letterPlaces[i].x, letterPlaces[i].y, 0);
            letters[i]->SetXform(&Placed::FixedX);
            letters[i]->SetYform(&Placed::FixedY);
            g_pGameState->Add(letters[i]);
            if (i < letterCount) letters[i]->SetFrame(code[i]);
            letters[i]->ctx->visible = 0;
            letters[i]->SetAnimating(0);
        }
    }
    if (ending) {
        if (g_pPlayerState->swirlyQTotal >= 48)
            g_pGameState->Add(new Entity(SPR_UNNAMED_RESULTS, 1000, 0, 0, 0));
    }
    if (ending) {
        SetTick((TickFn)&ResultsScreen::AddSecrets);
        sound = PlaySoundEffect(FX_UNNAMED_RESULTS_COUNT, 160, 0);
    } else SetTick((TickFn)&ResultsScreen::Reveal);
    if (!ending) g_pPlayerState->LevelDone();
}

#ifndef TARGET_PC
static inline void SeekEnding(GameState *const game) { game->level.SeekMovie(secondEnding); }
#endif
void ResultsScreen::Tick() {
    u8 restart = 0;
    u8 secret = 0;
    if (delay) delay--;
    if (pad->pressed & PADstart) {
        if (done) restart = 1;
        else Skip();
    } else if ((pad->pressed & PADRup) && ending && g_pPlayerState->SwirlyQTotal() >= 48) {
        if (done) {
            restart = 0;
            secret = 1;
        } else Skip();
    }
    if (!delay) {
        if (restart) {
            g_pGameState->SetNextLevel(99);
            if (ending) g_pPlayerState->Reset();
        } else if (secret) {
#ifdef TARGET_PC
            g_pGameState->SeekEnding();
#else
            SeekEnding(g_pGameState);
#endif
            g_pGameState->SetNextLevel(99);
        }
    }
    Update();
}

void ResultsScreen::Skip() {
    done = 1;
    if (!ending) {
        SetTick((TickFn)&ResultsScreen::SlideOut);
        PlaySoundEffect(FX_UNNAMED_RESULTS_DONE, 160, 0);
        u8 i = 0;
        while (1) {
            if (i >= letterCount) break;
            letters[i]->ctx->visible = 1;
            i++;
        }
    } else SetTick((TickFn)&ResultsScreen::Tick);
    secretPoints = 0;
    levelPoints = 0;
    lifePoints = 0;
    total = newTotal;
    StopSPUVoice(sound);
    sound = -1;
    PlaySoundEffect(FX_PICKUP_PRESENT_BALL, 160, 0);
}
void ResultsScreen::Reveal() {
    if ((g_pGameState->frame & 3) == 0) {
        if (lettersShown < letterCount) {
            PlaySoundEffect(FX_MENU_PASSWORD, 160, 0);
            letters[lettersShown]->ctx->visible = 1;
            lettersShown++;
        } else {
            wait = 60;
            SetTick((TickFn)&ResultsScreen::Pause);
        }
    }
    Tick();
}

void ResultsScreen::Pause() {
    if (--wait == 0) {
        SetTick((TickFn)&ResultsScreen::AddSecrets);
        sound = PlaySoundEffect(FX_UNNAMED_RESULTS_COUNT, 0xA0, 0);
    }
    Tick();
}
/* Everything found is added to the total, one point every four frames. */
void ResultsScreen::AddSecrets() {
    if (!(g_pGameState->frame & 3)) {
        if (secretPoints) { secretPoints--; total++; }
        else SetTick((TickFn)&ResultsScreen::AddLevels);
    }
    Tick();
}
void ResultsScreen::AddLevels() {
    if (!(g_pGameState->frame & 3)) {
        if (levelPoints) { levelPoints--; total++; }
        else SetTick((TickFn)&ResultsScreen::AddLives);
    }
    Tick();
}
void ResultsScreen::AddLives() {
    if (!(g_pGameState->frame & 3)) {
        if (lifePoints) { lifePoints--; total++; }
        else {
            StopSPUVoice(sound);
            sound = -1;
            PlaySoundEffect(FX_PICKUP_PRESENT_BALL, 0xA0, 0);
            done = 1;
            if (!ending) {
                SetTick((TickFn)&ResultsScreen::SlideOut);
                PlaySoundEffect(FX_UNNAMED_RESULTS_DONE, 0xA0, 0);
            } else SetTick((TickFn)&ResultsScreen::Tick);
        }
    }
    Tick();
}
void ResultsScreen::SlideOut() {
    x += fadeSteps[step];
    step++;
    if (step >= 32) {
        done = 1;
        SetTick((TickFn)&ResultsScreen::Tick);
    }
    Tick();
}
