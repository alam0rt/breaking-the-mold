/*
 * What the player can stand on, bump into and be hurt by, and turning a
 * position into one that sits on the edge of a tile.
 *
 * @symbol _vt.11PlayerVoice g_PlayerCallbackTable
 * @symbol _._11PlayerVoice EntityDestructor_WithSPUVoiceStop
 * @symbol _._6Entity       DestroyEntityAndFreeMemory
 */
#include "game.hh"

/* The player as its destructor sees it. */
struct PlayerVoice : Entity { u8 p100[0x74]; s32 soundHandle; ~PlayerVoice(); }; /* 174 */
PlayerVoice::~PlayerVoice() { StopSPUVoice(soundHandle); }

static inline s32 Quotient(s16 v, s32 scale) { return (v << 16) / scale; }
/* At 3/4 size a tile edge does not divide exactly: go up to the next pixel. */
static inline s16 Snap(s32 v, s32 scale) {
    if (scale == 0xC000 && (u32)((v & 3) - 1) < 2) v++;
    return v;
}

extern "C" {
s32 CheckTileCollisionOverride(Player *p, u8 *t);

s32 CheckCollisionAbove40(Player *p) {
    u8 t = EntityApplyMovementCallbacks(p, p->x, p->y - 0x40);
    CheckTileCollisionOverride(p, &t);
    return t != 0x65;
}
s32 CheckCollisionAbove41(Player *p) {
    u8 t = EntityApplyMovementCallbacks(p, p->x, p->y - 0x41);
    CheckTileCollisionOverride(p, &t);
    return t == 0x7D;
}
s32 CheckCollisionBelow1(Player *p) {
    u8 t = EntityApplyMovementCallbacks(p, p->x, p->y + 1);
    CheckTileCollisionOverride(p, &t);
    return t == 0x7D;
}

s16 TransformYCoordWithScaleSnapped(Entity *e, s16 v) { return Snap(((e->ToWorldY(v) & ~0xF) << 16) / e->scaleY, e->scaleX); }
s16 TransformXCoordWithScale(Entity *e, s16 v) { return Unscale(e->ToWorldX(v) & ~0xF, e->scaleX); }
s16 TransformXCoordWithScaleSnapped(Entity *e, s16 v) {
    s16 to = (e->ToWorldX(v) & ~0xF) + 0x10;
    s32 scale = e->scaleX;
    return Snap(Quotient(to, scale), scale);
}
s16 TransformYCoordWithScale(Entity *e, s16 v) { return Unscale(e->ToWorldY(v) | 0xF, e->scaleY); }

/* After its callers, or it is inlined into them. */
/* Tiles that hurt, unless the player is invulnerable: then they count as open. */
s32 CheckTileCollisionOverride(Player *p, u8 *t) {
    u8 v = *t;
    if ((u8)(v + 0x4B) < 3 || (v & 0xFF) == 0xC9 || (v & 0xFF) == 0xCB || (u8)(v + 0x23) < 3) {
        if (p->invuln != 0) { *t = 0x65; return 0; }
        return 1;
    }
    return 0;
}
}
