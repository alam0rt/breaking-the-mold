/*
 * The part of the pole drawn in front of the player: it copies them.
 */
#include "game.hh"
struct PoleFront : Entity {
    Player *player;                         /* 100 */
    void Tick() asm("ClimbPoleTackOnTickCallback");
    void ShowFrame(s16 f) { if (frame != f) SetAnimationFrameIndex(this, f); }
    void SetF38(u8 v) { ctx->f38 = v; }
    void SetTint(u8 r, u8 g, u8 b) { ctx->SetColour(r, g, b); }
};
void PoleFront::Tick() {
    flipX = player->flipX;
    x = player->x;
    y = player->y;
    u32 image = spriteId;
    switch (player->spriteId) {
    case 0x0628A800: image = 0xA628E009; break;
    case 0x112AE088: image = 0x8139A088; break;
    case 0x8569A090: image = 0x9629A000; break;
    case 0x0708A4A0: image = 0xD70880A4; break;
    case 0x052AA082: image = 0x0538A2EA; break;
    case 0x8524A880: image = 0x2524E089; break;
    }
    if (image != spriteId) SetEntitySpriteId(this, image, 1);
    s32 v = player->frame;
    s32 t = v << 16;
    if (frame != v) SetAnimationFrameIndex(this, t >> 16);
    u8 c[3];
    Player *p = player;
    c[0] = p->rgb[0];
    c[1] = p->rgb[1];
    SpriteContext *k = ctx;
    c[2] = p->rgb[2];
    k->SetColour(c[0], c[1], c[2]);
    SetF38(player->ctx->f38);
    SetSize(player->baseScaleX);
    s32 s = player->scaleX;
    scaleX = s;
    PlainScaleY() = s;
    EntityUpdateCallback(this);
}
