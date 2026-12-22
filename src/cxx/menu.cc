/*
 * @symbol __6EntityUisssUc       InitEntitySprite
 * @symbol __6EntityPUisss       InitEntityWithSprite
 * @symbol _vt.9Highlight        D_8001208C
 * @symbol _vt.10MenuButton      D_80012034
 * @symbol _vt.17LevelSelectButton D_80011F84
 * @symbol __17LevelSelectButtonUissP5PointUcPUci InitMenuLevelSelectButton
 * @symbol _vt.15SkullIconButton D_80011F2C
 * @symbol __15SkullIconButtonssPUc InitMenuSkullIconButton
 */
#include "game.hh"

extern "C" u32 D_8009CBE8;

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
    MenuButton(s16 x, s16 y) : Entity(0x10094096, 0x3E8, x, y, 0) { AttachCursor(); }
    void AttachCursor() asm("AttachCursorToButton");
    void Activate() {
        Highlight *h = highlight;
        active = 1;
        h->SetEvent((EventFn)&Highlight::OnEvent);
        SetEntitySpriteId(h, 0x63848E59, 1);
        h->SetQueued((TickFn)&Highlight::Idle);
    }
    void Deactivate() {
        Highlight *h = highlight;
        active = 0;
        h->SetEvent(0);
        SetEntitySpriteId(h, 0x39900619, 1);
    }
};

extern "C" {
void MenuActivateButton(MenuButton *b) {
    b->Activate();
}
void MenuDeactivateButton(MenuButton *b) {
    b->Deactivate();
}
void MenuActivateButtonWithReset(MenuButton *b) {
    b->Activate();
    b->ctx->visible = 0;
}
void MenuActivateLevelSelectButton(MenuButton *b) {
    b->Activate();
    b->ctx->visible = 0;
}
void MenuDeactivateLevelSelectButton(MenuButton *b) {
    b->Deactivate();
    b->ctx->visible = 1;
}
void MenuActivateSkullIconButton(MenuButton *b) {
    b->Activate();
    b->ctx->visible = 0;
}
void MenuDeactivateSkullIconButton(MenuButton *b) {
    b->Deactivate();
    b->ctx->visible = 1;
}
}

extern "C" void SetAnimationActive(Entity *e, u8 on);

void MenuButton::AttachCursor() {
    highlight = new Highlight(x + 0x6A, y + 0xE);
    AddEntityToSortedRenderList(g_pGameState, highlight);
    active = 0;
    SetXform((CoordFn)&Highlight::WorldX); SetYform((CoordFn)&Highlight::WorldY);
}
struct LevelSelectButton : MenuButton {
    Point *points;                          /* 108 */
    u8 f10C, p10D[3];
    u8 *selection;                          /* 110 */
    Entity *label;                          /* 114 */
    s32 f118;
    LevelSelectButton(u32 sprite, s16 x, s16 y, Point *pts, u8 f, u8 *sel, s32 g);
};
LevelSelectButton::LevelSelectButton(u32 sprite, s16 x, s16 y, Point *pts, u8 f, u8 *sel, s32 g) : MenuButton(x, y) {
    f10C = f; points = pts; selection = sel; f118 = g;
    label = new Entity(sprite, 0x7D0, points[*selection].x, points[*selection].y, 0);
    label->allocSize = 0x4B0;
    AddEntityToSortedRenderList(g_pGameState, label);
}
struct SkullIconButton : MenuButton {
    u8 *selection;                          /* 108 */
    Entity *icon;                           /* 10C */
    SkullIconButton(s16 x, s16 y, u8 *sel);
};
SkullIconButton::SkullIconButton(s16 x, s16 y, u8 *sel) : MenuButton(x, y) {
    selection = sel;
    icon = new Entity(0x81100030, 0x7D0, 0xE8, 0xAC, 0);
    icon->ctx->SetBlend(2);
    icon->allocSize = 0x4B0;
    AddEntityToSortedRenderList(g_pGameState, icon);
    SetAnimationActive(icon, 0);
    SetAnimationFrameIndex(icon, *selection);
}
