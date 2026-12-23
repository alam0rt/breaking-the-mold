/*
 * @symbol __9SpriteRefUi InitSpriteContextWrapper
 */
#include "game.hh"


u8 Player::CanMove(u8 left) {
    s32 d = 2;
    if (left) d = -2;
    u8 t0, t1, t2, t3;
    t0 = EntityApplyMovementCallbacks(this, x + d, y - 0xF);
    t1 = EntityApplyMovementCallbacks(this, x + d, y - 0x10);
    t2 = EntityApplyMovementCallbacks(this, x + d, y - 0x20);
    t3 = EntityApplyMovementCallbacks(this, x + d, y - 0x30);
    IsLethal(&t0);
    IsLethal(&t1);
    IsLethal(&t2);
    IsLethal(&t3);
    return t0 != 0x65 && t1 != 0x65 && t2 != 0x65 && t3 != 0x65;
}

struct SpriteAvailability { u8 p00[0x180]; u32 ids[7]; u8 count, current; }; /* 180, 19C, 19D */

extern "C" { extern u32 D_8009C3A8[]; }

static inline s32 NumSprites() { return 7; }

extern "C" {
void InitPlayerSpriteAvailability(SpriteAvailability *p) {
    p->current = 0xFF;
    p->count = 0;
    u32 *id = D_8009C3A8;
    for (s16 i = 0; i < NumSprites(); id++, i++) {
        SpriteRef s(*id);
        if (s.Size().x && s.Size().y) {
            p->ids[p->count] = *id;
            p->count++;
        }
    }
}
}

s16 Player::GroundY(u8 tile, s16 px, s16 py) {
    s16 wy = ToWorldY(py);
    s16 gy = (wy | 0xF) - g_pGameState->SlopeHeight(tile, ToWorldX(px));
    gy = Unscale(gy, scaleY);
    if (scaleX == 0xC000 && ((gy & 3) == 1 || (gy & 3) == 2)) gy++;
    return gy;
}
u8 Player::NearGround(u8 tile, s16 px, s16 py, s16 at) {
    s16 wy = ToWorldY(py);
    s16 gy = (wy | 0xF) - g_pGameState->SlopeHeight(tile, ToWorldX(px));
    gy = Unscale(gy, scaleY);
    return (u16)(at - gy) < 10;
}
