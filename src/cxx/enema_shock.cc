/*
 * The flash of the Universe Enema: a particle that starts at four times size.
 *
 * @symbol __6EntityUisssUc InitEntitySprite
 * @symbol _vt.8Particle D_80010BA8
 * @symbol __10EnemaShockG5Pointi InitUniverseEnemaShockEntity
 * @symbol _vt.10EnemaShock D_800108F0
 */
#include "game.hh"
#include "asset_names.hh"
#include "effects.hh"
inline Particle::Particle(u32 image, Point pos, u8 flip, s32 scale, s16 z, u8 flag) : Entity(image, z, pos.x, pos.y, flag) {
    allocSize = 1200;
    SetTick((TickFn)&Particle::Tick);
    SetEvent((EventFn)&Particle::OnEvent);
    EntitySetRenderFlags(this, 0);
    flipX = flip;
    if (scale != 0x10000) {
        scaleX = scale;
        scaleY = scale;
        SetSize(scale);
        SetXform((CoordFn)&Placed::ScaleX);
        SetYform((CoordFn)&Placed::ScaleY);
    }
    done = 0;
    left = 0;
    owner = 0;
}
EnemaShock::EnemaShock(Point pos, s32 scale) : Particle(SPR_FX_UNIVERSE_ENEMA_SHOCK, pos, 0, scale, 0x7D0, 0) {
    ctx->SetBlend(1);
    SetSize(0x40000);
    SetEvent((EventFn)&EnemaShock::OnEvent);
    SetTick((TickFn)&EnemaShock::Tick);
    raiseIn = 0;
}
