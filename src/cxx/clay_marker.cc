/*
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 * @symbol __6DebrisUissiiii     InitDebrisParticleEntity
 */
#include "game.hh"
struct ClayMarker : Entity {
    u8 p100[8]; s32 path; u8 p10C[0x1C]; Entity *rider; s16 dx, dy; Entity *arrow; s16 wait; /* 108, 128 .. 134 */
    void Wait() asm("ClayballIndicatorTimerTick");
    void Shatter() asm("ClayballState_DestroyWithDebris");
};
#define PIECE(sprite) AddEntityToSortedRenderList(g_pGameState, new Debris(sprite, x + dx, y + dy, baseScaleX))
void ClayMarker::Shatter() {
    if (arrow) arrow->ctx->visible = 0;
    Point pos;
    pos.x = x + dx;
    pos.y = y + dy;
    Particle *burst = new Particle(0xD6BC2450, pos, flipX, baseScaleX, 0x3D4, 0);
    burst->ctx->SetBlend(1);
    AddEntityToSortedRenderList(g_pGameState, burst);
    PIECE(0x463E6040);
    PIECE(0x46386040);
    PIECE(0x46346040);
    PIECE(0x462C6040);
    if (rider) {
        rider->Send(0x1006, 0, this);
        rider = 0;
    }
    if (path) SetRender(0);
    wait = 300;
    SetEvent(0);
    SetTick((TickFn)&ClayMarker::Wait);
    ctx->visible = 0;
}
