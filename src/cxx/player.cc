#include "game.hh"

extern "C" void CheckTileCollisionOverride(Entity *e, u8 *t);

extern "C" {
s32 CheckWallCollision(Player *p, u8 left) {
    s32 d = 2;
    if (left) d = -2;
    u8 t0, t1, t2, t3;
    t0 = EntityApplyMovementCallbacks(p, p->x + d, p->y - 0xF);
    t1 = EntityApplyMovementCallbacks(p, p->x + d, p->y - 0x10);
    t2 = EntityApplyMovementCallbacks(p, p->x + d, p->y - 0x20);
    t3 = EntityApplyMovementCallbacks(p, p->x + d, p->y - 0x30);
    CheckTileCollisionOverride(p, &t0);
    CheckTileCollisionOverride(p, &t1);
    CheckTileCollisionOverride(p, &t2);
    CheckTileCollisionOverride(p, &t3);
    return t0 != 0x65 && t1 != 0x65 && t2 != 0x65 && t3 != 0x65;
}
}

struct SpriteLookup { u8 p00[0xC]; Point size; u8 p10[8]; Point Size() { return size; } };
struct SpriteAvailability { u8 p00[0x180]; u32 ids[7]; u8 count, current; }; /* 180, 19C, 19D */

extern "C" { extern u32 D_8009C3A8[]; void InitSpriteContextWrapper(SpriteLookup *s, u32 id); }

static inline s32 NumSprites() { return 7; }

extern "C" {
void InitPlayerSpriteAvailability(SpriteAvailability *p) {
    p->current = 0xFF;
    p->count = 0;
    u32 *id = D_8009C3A8;
    for (s16 i = 0; i < NumSprites(); id++, i++) {
        SpriteLookup s;
        InitSpriteContextWrapper(&s, *id);
        if (s.Size().x && s.Size().y) {
            p->ids[p->count] = *id;
            p->count++;
        }
    }
}
}

extern "C" {
s16 PlayerApplyPositionWithCollision(Entity *e, u8 tile, s16 px, s16 py) {
    s16 wy = e->ToWorldY(py);
    s16 gy = (wy | 0xF) - GetSlopeHeightAtSubpixel(g_pGameState, tile, e->ToWorldX(px));
    gy = Unscale(gy, e->scaleY);
    if (e->scaleX == 0xC000 && ((gy & 3) == 1 || (gy & 3) == 2)) gy++;
    return gy;
}
u8 IsEntityNearSoundTrigger(Entity *e, u8 tile, s16 px, s16 py, s16 at) {
    s16 wy = e->ToWorldY(py);
    s16 gy = (wy | 0xF) - GetSlopeHeightAtSubpixel(g_pGameState, tile, e->ToWorldX(px));
    gy = Unscale(gy, e->scaleY);
    return (u16)(at - gy) < 10;
}
}
