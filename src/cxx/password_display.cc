/*
 * The password as it is typed in: twelve buttons and a cursor.
 *
 * @symbol __15PasswordDisplayssPUcT3 InitPasswordDisplayEntity
 * @symbol _vt.15PasswordDisplay D_80011ED4
 * @symbol _vt.10MenuButton D_80012034
 * @symbol __6EntityUisssUc InitEntitySprite
 */
#include "game.hh"
extern "C" {
extern Point D_8009CB4C[];
void SetAnimationActive(Entity *e, u8 on);
}
struct MenuButton : Entity {
    Entity *highlight; u8 active, p105[3];  /* 100, 104 */
    MenuButton(s16 x, s16 y) : Entity(0x10094096, 0x3E8, x, y, 0) { AttachCursor(); }
    void AttachCursor() asm("AttachCursorToButton");
    ~MenuButton();
};
struct PasswordDisplay : MenuButton {
    Entity *letters[12], *cursor; u8 *count, *buttons; /* 108, 138, 13C, 140 */
    PasswordDisplay(s16 x, s16 y, u8 *b, u8 *n);
    ~PasswordDisplay();
};
PasswordDisplay::PasswordDisplay(s16 x, s16 y, u8 *b, u8 *n) : MenuButton(x, y) {
    buttons = b;
    count = n;
    cursor = new Entity(0x3099991B, 0x7D0, D_8009CB4C[*count % 12].x, D_8009CB4C[*count % 12].y, 0);
    cursor->ctx->visible = 0;
    AddEntityToSortedRenderList(g_pGameState, cursor);
    for (u8 i = 0; i < 12; i++) {
        letters[i] = new Entity(0xEC95689B, 0x7D0, D_8009CB4C[i].x, D_8009CB4C[i].y, 0);
        AddEntityToSortedRenderList(g_pGameState, letters[i]);
        if (i < *count) SetAnimationFrameIndex(letters[i], buttons[i]);
        else letters[i]->ctx->visible = 0;
        SetAnimationActive(letters[i], 0);
    }
}
