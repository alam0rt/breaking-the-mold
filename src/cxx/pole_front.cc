/*
 * The part of the pole drawn in front of the player: it copies them.
 */
#include "game.hh"
#include "asset_names.hh"
struct PoleFront : Entity {
    Player *player;                         /* 100 */
    void Tick() asm("ClimbPoleTackOnTickCallback");
    void ShowFrame(s16 f) { if (frame != f) SetAnimationFrameIndex(this, f); }
    void SetGhost(u8 v) { ctx->ghost = v; }
    void SetTint(u8 r, u8 g, u8 b) { ctx->SetColour(r, g, b); }
};
void PoleFront::Tick() {
    flipX = player->flipX;
    x = player->x;
    y = player->y;
    u32 image = spriteId;
    switch (player->spriteId) {
    case SPR_KLAY_CLIMB_POLE_LAND: image = SPR_KLAY_CLIMB_POLE_LAND_TACK_ON; break;
    case SPR_KLAY_CLIMB_POLE_BLINK: image = SPR_KLAY_CLIMB_POLE_BLINK_TACK_ON; break;
    case SPR_KLAY_CLIMB_POLE_DOWN: image = SPR_KLAY_CLIMB_POLE_DOWN_TACK_ON; break;
    case SPR_KLAY_CLIMB_POLE_IDLE: image = SPR_KLAY_CLIMB_POLE_IDLE_TACK_ON; break;
    case SPR_KLAY_CLIMB_POLE_UP: image = SPR_KLAY_CLIMB_POLE_UP_TACK_ON; break;
    case SPR_KLAY_CLIMB_POLE_FALL: image = SPR_KLAY_CLIMB_POLE_FALL_TACK_ON; break;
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
    SetGhost(player->ctx->ghost);
    SetSize(player->baseScaleX);
    s32 s = player->scaleX;
    scaleX = s;
    PlainScaleY() = s;
    EntityUpdateCallback(this);
}
