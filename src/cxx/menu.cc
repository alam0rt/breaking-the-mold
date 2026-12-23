/*
 * Menu buttons extend Entity's three slots by seven input operations.
 * PAL stores these tables in reverse class order, 80011ED4..8001208B.
 *
 * @symbol __6EntityUisssUc InitEntitySprite
 * @symbol __6EntityPUisss InitEntityWithSprite
 * @symbol _._6Entity DestroyEntityAndFreeMemory
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 * @symbol __9SpriteRefUi InitSpriteContextWrapper
 * @symbol _vt.10MenuCursor D_800120AC
 * @symbol _vt.9Highlight D_8001208C
 * @symbol _vt.10MenuButton D_80012034
 * @symbol _vt.10PageButton D_80011FDC
 * @symbol _vt.17LevelSelectButton D_80011F84
 * @symbol _vt.15SkullIconButton D_80011F2C
 * @symbol _vt.15PasswordDisplay D_80011ED4
 * @symbol _vt.8MenuLogo D_80011EB4
 * @symbol _vt.11OptionsMenu D_80011E94
 * @symbol __17LevelSelectButtonUissP5PointUcPUcP11OptionsMenu InitMenuLevelSelectButton
 * @symbol __15SkullIconButtonssPUc InitMenuSkullIconButton
 * @symbol __15PasswordDisplayssPUcT3 InitPasswordDisplayEntity
 * @symbol __8MenuLogo InitMenuLogoEntity
 * @symbol __11OptionsMenuP3PadPUcUc InitMenuEntity
 * @symbol _._11OptionsMenu OptionsMenuDestroyCallback
 * @symbol _._15PasswordDisplay EndingEntityDestroyCallback_2034
 * @symbol _._15SkullIconButton EndingEntityDestroyCallback_2034_V2
 * @symbol _._17LevelSelectButton EndingEntityDestroyCallback_2034_V3
 * @symbol _._10PageButton EndingEntityDestroyCallback_2034_V4
 * @symbol _._10MenuButton EndingEntityDestroyCallback_2034_V5
 * @symbol _._9Highlight EndingEntityDestroyCallback_208C
 * @symbol _._10MenuCursor EndingEntityDestroyCallback_20AC
 * @const SetupMenuIdleAnimation D_800A6050
 */
#include "menu.hh"
#include "asset_names.hh"
#include "events.hh"

extern "C" {
extern u32 D_8009CBDC, D_8009CBE8, D_8009CBF8[], D_8009CC08[];
extern u8 D_8009CB00[12], D_800A6041, D_800A6042;
/* Defined in this file, so reached through $gp. */
u8 D_800A6043 = 0, D_800A6045 = 0;
extern u8 D_800A607E, D_800A607F, D_800A6080;
struct TitleButton { s16 x, y; u8 page, p05; };
extern TitleButton D_8009CB0C[];
extern Point D_8009CB24[], D_8009CB38[], D_8009CB4C[], D_800A6048[];
void SetAnimationActive(Entity *e, u8 on);
void PlaySoundEffect(u32 id, s32 pan, s32 flag);
u8 DecodePassword(PlayerState *ps, u8 *buttons, u8 n);
void SeekToLevelInSequence(u8 *level, u8 which, u8 stage, u8 last);
}

struct MenuCursor : Entity {
    u8 p100[4];
    void Idle() asm("SetupMenuIdleAnimation");
    s16 WorldX(s16 v) asm("GetWorldPositionX");
    s16 WorldY(s16 v) asm("GetWorldPositionY");
    MenuCursor(s16 x, s16 y) : Entity(&D_8009CBDC, 0x7D0, x, y) {
        SetXform((CoordFn)&MenuCursor::WorldX);
        SetYform((CoordFn)&MenuCursor::WorldY);
        EntitySetState(this, (TickFn)&MenuCursor::Idle);
    }
};

struct Highlight : Entity {
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("MenuButtonCallback");
    void Idle() asm("MenuSetEntityIdle2");
    s16 WorldX(s16 v) asm("GetWorldPositionX");
    s16 WorldY(s16 v) asm("GetWorldPositionY");
    Highlight(s16 x, s16 y) : Entity(&D_8009CBE8, 0x7D0, x, y) {
        SetXform((CoordFn)&Highlight::WorldX);
        SetYform((CoordFn)&Highlight::WorldY);
    }
};

struct MenuButton : Entity {
    Highlight *highlight;                   /* 100 */
    u8 active, p105[3];                     /* 104 */
    MenuButton(s16 x, s16 y) : Entity(SPR_MENU_BUTTON_NAV, 0x3E8, x, y, 0) { AttachCursor(); }
    void AttachCursor() asm("AttachCursorToButton");
    virtual void Select() asm("MenuActivateButton");            /* 20 */
    virtual void Deselect() asm("MenuDeactivateButton");        /* 28 */
    virtual void Confirm(u8 start) asm("EndingNoopCallback_80079fa8");
    virtual void Cancel() asm("Menu_PlayConfirmSound");         /* 38 */
    virtual void Right() asm("EndingNoopCallback_80079fa0");
    virtual void Left() asm("EndingNoopCallback_80079f98");
    virtual void Press(u8 button) asm("EndingNoopCallback_80079f90"); /* 50 */
};

void MenuButton::AttachCursor() {
    highlight = new Highlight(x + 0x6A, y + 0xE);
    AddEntityToSortedRenderList(g_pGameState, highlight);
    active = 0;
    SetXform((CoordFn)&Highlight::WorldX);
    SetYform((CoordFn)&Highlight::WorldY);
}

void MenuButton::Select() {
    Highlight *h = highlight;
    active = 1;
    h->SetEvent((EventFn)&Highlight::OnEvent);
    SetEntitySpriteId(h, SPR_MENU_HIGHLIGHT_ACTIVE, 1);
    h->SetQueued((TickFn)&Highlight::Idle);
}

void MenuButton::Deselect() {
    Highlight *h = highlight;
    active = 0;
    h->SetEvent(0);
    SetEntitySpriteId(h, SPR_MENU_HIGHLIGHT_IDLE, 1);
}

struct PageButton : MenuButton {
    u8 page, back;                          /* 108 */
    PageButton(s16 x, s16 y, u8 p, u8 b) : MenuButton(x, y) { back = b; page = p; }
    void Select() asm("MenuActivateButtonWithReset");
    void Deselect() asm("FINN_ClearSubentityState");
    void Confirm(u8 start) asm("Menu_PlaySelectSoundIfEnabled");
    void Cancel() asm("Menu_PlayConfirmSoundIfEnabled");
};

void PageButton::Select() {
    MenuButton::Select();
    ctx->visible = 0;
}

void PageButton::Deselect() {
    MenuButton::Deselect();
    ctx->visible = 1;
}

/* An audio setting. The label moves along a row of points. */
struct LevelSelectButton : MenuButton {
    Point *points;                          /* 108 */
    u8 count, p10D[3];
    u8 *selection;                          /* 110 */
    Entity *label;                          /* 114 */
    OptionsMenu *menu;                      /* 118 */
    LevelSelectButton(u32 sprite, s16 x, s16 y, Point *pts, u8 n, u8 *sel, OptionsMenu *m);
    void Select() asm("MenuActivateLevelSelectButton");
    void Deselect() asm("MenuDeactivateLevelSelectButton");
    void Confirm(u8 start) asm("func_80075B7C");
    void Right() asm("Menu_IncrementSelection");
    void Left() asm("Menu_DecrementAndPlaySound");
};

LevelSelectButton::LevelSelectButton(u32 sprite, s16 x, s16 y, Point *pts, u8 n, u8 *sel, OptionsMenu *m) : MenuButton(x, y) {
    count = n; points = pts; selection = sel; menu = m;
    label = new Entity(sprite, 0x7D0, points[*selection].x, points[*selection].y, 0);
    label->allocSize = 0x4B0;
    AddEntityToSortedRenderList(g_pGameState, label);
}

void LevelSelectButton::Select() {
    MenuButton::Select();
    ctx->visible = 0;
}

void LevelSelectButton::Deselect() {
    MenuButton::Deselect();
    ctx->visible = 1;
}

struct SkullIconButton : MenuButton {
    u8 *selection;                          /* 108 */
    Entity *icon;                           /* 10C */
    SkullIconButton(s16 x, s16 y, u8 *sel);
    void Select() asm("MenuActivateSkullIconButton");
    void Deselect() asm("MenuDeactivateSkullIconButton");
    void Confirm(u8 start) asm("func_80075F24");
    void Right() asm("Menu_CycleOptionAndPlaySound");
    void Left() asm("Menu_DecrementCounter");
};

SkullIconButton::SkullIconButton(s16 x, s16 y, u8 *sel) : MenuButton(x, y) {
    selection = sel;
    icon = new Entity(SPR_MENU_SKULL_ICON, 0x7D0, 0xE8, 0xAC, 0);
    icon->ctx->SetBlend(2);
    icon->allocSize = 0x4B0;
    AddEntityToSortedRenderList(g_pGameState, icon);
    SetAnimationActive(icon, 0);
    SetAnimationFrameIndex(icon, *selection);
}

void SkullIconButton::Select() {
    MenuButton::Select();
    ctx->visible = 0;
}

void SkullIconButton::Deselect() {
    MenuButton::Deselect();
    ctx->visible = 1;
}

struct PasswordDisplay : MenuButton {
    Entity *letters[12], *cursor;           /* 108, 138 */
    u8 *count, *buttons;                    /* 13C, 140 */
    PasswordDisplay(s16 x, s16 y, u8 *b, u8 *n);
    void Select() asm("PasswordDigitSelectActive");
    void Deselect() asm("PasswordDigitSelectInactive");
    void Confirm(u8 start) asm("PasswordSubmitEventHandler");
    void Cancel() asm("EndingNoopCallback_80079dec");
    void Left() asm("PasswordBackspaceHandler");
    void Press(u8 button) asm("PasswordDigitInputHandler");
    void MoveCursor() {
        cursor->x = D_8009CB4C[(u8)(*count % 12)].x;
        cursor->y = D_8009CB4C[(u8)(*count % 12)].y;
    }
};

PasswordDisplay::PasswordDisplay(s16 x, s16 y, u8 *b, u8 *n) : MenuButton(x, y) {
    buttons = b;
    count = n;
    cursor = new Entity(SPR_OPTION_PASSWORD_CURSOR, 0x7D0, D_8009CB4C[*count % 12].x, D_8009CB4C[*count % 12].y, 0);
    cursor->ctx->visible = 0;
    AddEntityToSortedRenderList(g_pGameState, cursor);
    for (u8 i = 0; i < 12; i++) {
        letters[i] = new Entity(SPR_OPTION_PASSWORD_BUTTONS, 0x7D0, D_8009CB4C[i].x, D_8009CB4C[i].y, 0);
        AddEntityToSortedRenderList(g_pGameState, letters[i]);
        if (i < *count) SetAnimationFrameIndex(letters[i], buttons[i]);
        else letters[i]->ctx->visible = 0;
        SetAnimationActive(letters[i], 0);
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
        u8 level = DecodePassword(g_pPlayerState, buttons, *count);
        if (level) {
            SeekToLevelInSequence(g_pGameState->level, level, 1, 1);
            PlaySoundEffect(FX_PICKUP_CURLY, 0xA0, 0);
            D_800A6045 = 99;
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
        PlaySoundEffect(0x880C1E, 0xA0, 0);
    }
}

void PasswordDisplay::Press(u8 button) {
    if (*count < 12) {
        buttons[*count] = button;
        SetAnimationFrameIndex(letters[*count], button);
        letters[*count]->ctx->visible = 1;
        ++*count;
        MoveCursor();
        if (*count >= 12) cursor->ctx->visible = 0;
        PlaySoundEffect(0x880C1E, 0xA0, 0);
    }
}

struct MenuLogo : Entity {
    u8 step;                                /* 100 */
    MenuLogo();
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("MenuLogoAnimEventHandler");
    ~MenuLogo();
};

MenuLogo::MenuLogo() : Entity(D_8009CBF8, 0x44C, 0x9F, 0xA8) {
    SetEvent((EventFn)&MenuLogo::OnEvent);
    step = 0;
}

s32 MenuLogo::OnEvent(u16 ev, s32 arg, Entity *from) {
    if (ev == EV_ANIM_END) {
        if (++step < 3) SetEntitySpriteId(this, D_8009CBF8[step], 1);
        else g_pGameState->Send(EV_GAME, 0, this);
    }
    return 0;
}

OptionsMenu::OptionsMenu(Pad *p, u8 *levels, u8 n) : Entity(SPR_OBJECT_BALL_COLLECT_ONE, 0x3E8, 0, 0, 1) {
    D_800A6045 = 0;
    idleFrames = 0;
    ctx->visible = 0;
    count = 0;
    current = 0;
    allocSize = 0x3E8;
    pad = p;
    demos = levels;
    demoCount = n;
    SetTick((TickFn)&OptionsMenu::Tick);
    UpdateBackground();
    u8 page = g_pGameState->StageIndex();
    if (page > 4) page = 1;
    switch (page) {
    case 2: Password(); break;
    case 3: SoundMode(); break;
    case 4: Options(); break;
    case 1: Title(); break;     /* its own line: the original keeps the 1 in a register */
    default: Title(); break;
    }
    if (count) items[current]->Select();
}

OptionsMenu::~OptionsMenu() {
    u8 page = g_pGameState->StageIndex();
    if (page > 4) page = 1;
    switch (page) {
    case 3: SaveBackgroundColour(); break;
    case 4: SaveAudio(); break;
    }
}

inline void OptionsMenu::Add(MenuButton *b) {
    items[count] = b;
    AddEntityToSortedRenderList(g_pGameState, items[count]);
    count++;
}

static inline bool Exists(SpriteRef &s) { return s.Size().x != 0 && s.Size().y != 0; }

void OptionsMenu::Title() {
    AddEntityToSortedRenderList(g_pGameState, new Entity(SPR_OPTION_CLOCK_01, 0x7D0, 0xA0, 0xA8, 0));
    AddEntityToSortedRenderList(g_pGameState, new Entity(SPR_OPTION_GEAR_01, 0x7D0, 0xA0, 0xA8, 0));
    AddEntityToSortedRenderList(g_pGameState, new Entity(SPR_OPTION_GEAR_02, 0x7D0, 0xA0, 0xA8, 0));
    AddEntityToSortedRenderList(g_pGameState, new Entity(SPR_OPTION_GEAR_03, 0x7D0, 0xA0, 0xA8, 0));
    AddEntityToSortedRenderList(g_pGameState, new Entity(SPR_OPTION_SKULL_01, 0x7D0, 0xA0, 0xA8, 0));
    AddEntityToSortedRenderList(g_pGameState, new MenuCursor(0xA0, 0xA8));
    for (u8 i = 0; i < 4; i++) Add(new PageButton(D_8009CB0C[i].x, D_8009CB0C[i].y, D_8009CB0C[i].page, 0));
    /* The logo in the middle: the first of three that this disc has. */
    u32 *id = D_8009CC08;
    sprite.Load(*id);
    while (*id) {
        SpriteRef s(*id);
        if (Exists(s)) break;
        id++;
    }
    if (*id) {
        if (*id == SPR_OPTION_WILLIE_01) {
            AddEntityToSortedRenderList(g_pGameState, new MenuLogo);
        } else {
            Point pos;
            pos.x = 0x9F;
            pos.y = 0xA8;
            AddEntityToSortedRenderList(g_pGameState, new Particle(*id, pos, 0, 0x10000, 0x3D4, 0));
        }
    }
}

void OptionsMenu::Password() {
    Add(new PasswordDisplay(0x24, 0x69, D_8009CB00, &D_800A6041));
    Add(new PageButton(0x20, 0x85, 1, 1));
    current = 1;
}

void OptionsMenu::SoundMode() {
    Add(new SkullIconButton(0x5F, 0x9B, &D_800A6042));
    Add(new PageButton(0x59, 0xB7, 1, 1));
    current = 1;
}

void OptionsMenu::Options() {
    effects = D_800A607F;
    music = D_800A6080;
    mode = D_800A607E - 1;
    Add(new LevelSelectButton(SPR_OPTION_SOUND_NEEDLE, 0x29, 0x41, D_800A6048, 2, &mode, this));
    Add(new LevelSelectButton(SPR_OPTION_SOUND_NEEDLE, 0x2B, 0x5E, D_8009CB24, 5, &music, this));
    Add(new LevelSelectButton(SPR_OPTION_SOUND_NEEDLE, 0x29, 0x7F, D_8009CB38, 5, &effects, this));
    Add(new PageButton(0x29, 0xA2, 1, 1));
    current = 3;
}

void OptionsMenu::Tick() {
    u8 page = g_pGameState->StageIndex();
    if (page > 4) page = 1;
    if (pad->held) idleFrames = 0;
    else if (page == 1 && ++idleFrames > 1800 && demoCount) {
        SeekToLevelInSequence(g_pGameState->level, demos[D_800A6043], 1, 0);
        g_pGameState->nextLevel = 99;
        g_pGameState->demo = 1;
        if (++D_800A6043 >= demoCount) D_800A6043 = 0;
    }
    Input();
    Update();
    if (D_800A6045) {
        countdown = 20;
        SetTick((TickFn)&OptionsMenu::Countdown);
    }
}

void OptionsMenu::Input() {
    if (!count) return;
    if (pad->pressed & 0x4000) {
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
    } else if (pad->pressed & 0x1000) {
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
    if (pad->pressed & 0x8000) {
        items[current]->Left();
        heldFor = 0;
    } else if (pad->held & 0x8000) {
        if (++heldFor > 10) {
            items[current]->Left();
            heldFor = 0;
        }
    } else if (pad->pressed & 0x2000) {
        items[current]->Right();
        heldFor = 0;
    } else if (pad->held & 0x2000) {
        if (++heldFor > 10) {
            items[current]->Right();
            heldFor = 0;
        }
    }
    if ((pad->pressed & 0x40) || (pad->pressed & 0x800)) items[current]->Confirm((pad->pressed >> 11) & 1);
    else if (pad->pressed & 0x10) items[current]->Cancel();
    if (pad->pressed & 0x10) items[current]->Press(2);
    else if (pad->pressed & 0x80) items[current]->Press(1);
    else if (pad->pressed & 0x20) items[current]->Press(3);
    else if (pad->pressed & 0x40) items[current]->Press(0);
    else if (pad->pressed & 0x4) items[current]->Press(4);
    else if (pad->pressed & 0x1) items[current]->Press(5);
    else if (pad->pressed & 0x8) items[current]->Press(6);
    else if (pad->pressed & 0x2) items[current]->Press(7);
}
