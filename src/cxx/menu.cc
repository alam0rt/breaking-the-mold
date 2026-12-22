#include "game.hh"

struct Highlight : Entity {
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("MenuButtonCallback");
    void Idle() asm("MenuSetEntityIdle2");
};
struct MenuButton : Entity {
    Highlight *highlight;                   /* 100 */
    u8 active;                              /* 104 */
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
