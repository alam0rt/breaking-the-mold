/*
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 * @symbol __6DebrisUissiiii          InitDebrisParticleEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "platform.hh"
#define PIECE(sprite) AddEntityToSortedRenderList(g_pGameState, new Debris(sprite, x + at.x, y + at.y, baseScaleX))
void ClockPlatform::Shatter() {
    if (hand) hand->ctx->visible = 0;
    Point pos;
    pos.x = x + at.x;
    pos.y = y + at.y;
    Particle *burst = new Particle(SPR_SHUTTLE_EXPLODE, pos, flipX, baseScaleX, 0x3D4, 0);
    burst->ctx->SetBlend(1);
    AddEntityToSortedRenderList(g_pGameState, burst);
    PIECE(SPR_SHUTTLE_EXPLODE_PIECE_01);
    PIECE(SPR_SHUTTLE_EXPLODE_PIECE_02);
    PIECE(FX_PLAYER_SWIM_PRE);
    PIECE(SPR_SHUTTLE_EXPLODE_PIECE_04);
    if (rider) {
        rider->Send(EV_CARRIER_GONE, 0, this);
        rider = 0;
    }
    if (points) SetRender(0);
    timer = 300;
    SetEvent(0);
    SetTick((TickFn)&ClockPlatform::HiddenTick);
    ctx->visible = 0;
}
