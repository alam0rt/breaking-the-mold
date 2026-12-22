/*
 * The pages of the menu: the title, the password, the sound mode and the
 * options. Each page makes its buttons and puts the cursor on one of them.
 *
 * @symbol __6EntityUisssUc       InitEntitySprite
 * @symbol __6EntityPUisss       InitEntityWithSprite
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 * @symbol __15PasswordDisplayssP5PointPUc InitPasswordDisplayEntity
 * @symbol __9SpriteRefUi        InitSpriteContextWrapper
 * @symbol _vt.10MenuButton      D_80012034
 * @symbol _vt.10PageButton      D_80011FDC
 * @symbol _vt.17LevelSelectButton D_80011F84
 * @symbol _vt.15SkullIconButton D_80011F2C
 * @symbol _vt.10MenuCursor      D_800120AC
 * @symbol _vt.8MenuLogo         D_80011EB4
 * @const SetupMenuIdleAnimation D_800A6050
 */
#include "game.hh"

extern "C" {
extern Point D_8009CB00[], D_8009CB24[], D_8009CB38[], D_800A6048[];
struct TitleButton { s16 x, y; u8 page, p05; };
extern TitleButton D_8009CB0C[];
extern u32 D_8009CBDC, D_8009CBF8, D_8009CC08[];
extern u8 D_800A6041, D_800A6042, D_800A607E, D_800A607F, D_800A6080;
void SetAnimationActive(Entity *e, u8 on);
}
struct Screen2D : Entity {
    s16 WorldX(s16 v) asm("GetWorldPositionX");
    s16 WorldY(s16 v) asm("GetWorldPositionY");
};
struct MenuButton : Entity {
    Entity *highlight; u8 active, p105[3];  /* 100, 104 */
    MenuButton(s16 x, s16 y) : Entity(0x10094096, 0x3E8, x, y, 0) { AttachCursor(); }
    void AttachCursor() asm("AttachCursorToButton");
    ~MenuButton();
};
/* Goes to another page. */
struct PageButton : MenuButton {
    u8 page, back;                          /* 108 */
    PageButton(s16 x, s16 y, u8 p, u8 b) : MenuButton(x, y) { back = b; page = p; }
    ~PageButton();
};
struct OptionsMenu;
/* Steps a number up and down; its label moves along a row of points. */
struct LevelSelectButton : MenuButton {
    Point *points; u8 last, p10D[3]; u8 *selection; Entity *label; OptionsMenu *menu; /* 108 .. 118 */
    LevelSelectButton(u32 sprite, s16 x, s16 y, Point *pts, u8 n, u8 *sel, OptionsMenu *m) : MenuButton(x, y) {
        last = n; points = pts; selection = sel; menu = m;
        label = new Entity(sprite, 0x7D0, points[*selection].x, points[*selection].y, 0);
        label->allocSize = 0x4B0;
        AddEntityToSortedRenderList(g_pGameState, label);
    }
    ~LevelSelectButton();
};
struct SkullIconButton : MenuButton {
    u8 *selection; Entity *icon;            /* 108 */
    SkullIconButton(s16 x, s16 y, u8 *sel) : MenuButton(x, y) {
        selection = sel;
        icon = new Entity(0x81100030, 0x7D0, 0xE8, 0xAC, 0);
        icon->ctx->SetBlend(2);
        icon->allocSize = 0x4B0;
        AddEntityToSortedRenderList(g_pGameState, icon);
        SetAnimationActive(icon, 0);
        SetAnimationFrameIndex(icon, *selection);
    }
    ~SkullIconButton();
};
struct PasswordDisplay : MenuButton { u8 p108[0x3C]; PasswordDisplay(s16 x, s16 y, Point *pts, u8 *sel); };
struct MenuCursor : Entity {
    u8 p100[4];
    void Idle() asm("SetupMenuIdleAnimation");
    MenuCursor(s16 x, s16 y) : Entity(&D_8009CBDC, 0x7D0, x, y) {
        SetXform((CoordFn)&Screen2D::WorldX);
        SetYform((CoordFn)&Screen2D::WorldY);
        EntitySetState(this, (TickFn)&MenuCursor::Idle);
    }
    ~MenuCursor();
};
struct MenuLogo : Entity {
    u8 step;                                /* 100 */
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("MenuLogoAnimEventHandler");
    MenuLogo(s16 x, s16 y) : Entity(&D_8009CBF8, 0x44C, x, y) {
        SetEvent((EventFn)&MenuLogo::OnEvent);
        step = 0;
    }
    ~MenuLogo();
};

struct OptionsMenu : Entity {
    Pad *pad; MenuButton *items[10]; u8 count, current, effects, music, mode, heldFor; /* 100, 104, 12C */
    void Add(MenuButton *b) {
        items[count] = b;
        AddEntityToSortedRenderList(g_pGameState, items[count]);
        count++;
    }
    void Title() asm("InitMenuStage1");
    void Password() asm("InitMenuStage2");
    void SoundMode() asm("InitMenuStage3");
    void Options() asm("InitMenuStage4");
};
static inline bool Exists(SpriteRef &s) { return s.Size().x != 0 && s.Size().y != 0; }

void OptionsMenu::Title() {
    AddEntityToSortedRenderList(g_pGameState, new Entity(0x68C01218, 0x7D0, 0xA0, 0xA8, 0));
    AddEntityToSortedRenderList(g_pGameState, new Entity(0x3080840D, 0x7D0, 0xA0, 0xA8, 0));
    AddEntityToSortedRenderList(g_pGameState, new Entity(0x3080820D, 0x7D0, 0xA0, 0xA8, 0));
    AddEntityToSortedRenderList(g_pGameState, new Entity(0x30808E0D, 0x7D0, 0xA0, 0xA8, 0));
    AddEntityToSortedRenderList(g_pGameState, new Entity(0x38A0C119, 0x7D0, 0xA0, 0xA8, 0));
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
        if (*id == 0x40B18011) {
            AddEntityToSortedRenderList(g_pGameState, new MenuLogo(0x9F, 0xA8));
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
    Add(new LevelSelectButton(0xE289C059, 0x29, 0x41, D_800A6048, 2, &mode, this));
    Add(new LevelSelectButton(0xE289C059, 0x2B, 0x5E, D_8009CB24, 5, &music, this));
    Add(new LevelSelectButton(0xE289C059, 0x29, 0x7F, D_8009CB38, 5, &effects, this));
    Add(new PageButton(0x29, 0xA2, 1, 1));
    current = 3;
}
