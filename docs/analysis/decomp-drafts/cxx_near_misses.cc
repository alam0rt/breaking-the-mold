/*
 * Close C++ drafts that do not match yet. Not built.
 * To try one, copy it into a .cc that includes src/cxx/game.hh and run
 * tools/cxx_check.py on it.
 */
#include "../../../src/cxx/game.hh"

struct HPBar : Entity { u8 hp; };
struct FadeSparkle : Entity { u8 p100, timer; };
struct RGB { u8 r, g, b; };
struct Tack : Entity {
    Player *owner;
    void SetBase(s32 v) { baseScaleX = v; baseScaleY = v; }
    void SetScale(s32 v) { scaleX = v; scaleY = v; }
    void SetSemi(u8 v) { ctx->f38 = v; }
};

extern "C" {
/* 73/74: the sll of n is scheduled before the load of e->frame, not after. */
void BossHPBarTickCallback(HPBar *e) {
    s32 m = e->hp;
    u8 state = g_pPlayerState->bossHP;
    s32 d = m - state;
    s16 n = d;
    if (m - 1 < d) {
        if (state == 0) g_pGameState->Send(3, 0, e);
        n = e->hp - 1;
    }
    s16 cur = e->frame;
    s32 f = n;
    if (cur != f) {
        SetAnimationTargetFrameIndex(e, f);
        SetAnimationFrameIndex(e, f);
        EntitySetRenderFlags(e, 0);
    }
    EntityUpdateCallback(e);
}

/* 25/29: the ROM shifts into v0 and adds 0x40 into v1; gcc uses v1 for both. */
void BackgroundSparkleFadeTickCallback(FadeSparkle *e) {
    if (e->timer) {
        s32 n = e->timer - 1;
        u8 t = n;
        e->timer = t;
        s32 c;
        if (t > 10) c = (20 - n) << 4;
        else c = n << 4;
        u8 v = c + 0x40;
        e->ctx->SetColour(v, v, 0x40);
    }
    EntityUpdateCallback(e);
}

/* 111/119: the ROM re-extends the owner's frame (sll/sra) before the call.
 * Reading the colour through an inline getter gave 113. */
void ClimbPoleTackOnTickCallback(Tack *e) {
    e->flipX = e->owner->flipX;
    e->x = e->owner->x;
    e->y = e->owner->y;
    u32 id = e->spriteId;
    switch (e->owner->spriteId) {
        case 0x628A800:
            id = 0xA628E009;
            break;
        case 0x112AE088:
            id = 0x8139A088;
            break;
        case 0x8569A090:
            id = 0x9629A000;
            break;
        case 0x708A4A0:
            id = 0xD70880A4;
            break;
        case 0x52AA082:
            id = 0x538A2EA;
            break;
        case 0x8524A880:
            id = 0x2524E089;
            break;
    }
    if (id != e->spriteId) SetEntitySpriteId(e, id, 1);
    s32 f = e->owner->frame;
    if (e->frame != f) SetAnimationFrameIndex(e, f);
    RGB c;
    c.r = e->owner->rgb[0];
    c.g = e->owner->rgb[1];
    c.b = e->owner->rgb[2];
    e->ctx->SetColour(c.r, c.g, c.b);
    e->SetSemi(e->owner->ctx->f38);
    e->SetBase(e->owner->baseScaleX);
    e->SetScale(e->owner->scaleX);
    EntityUpdateCallback(e);
}
}
