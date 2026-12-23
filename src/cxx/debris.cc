/*
 * A piece of debris: thrown up, and pulled down again.
 *
 * @symbol __6EntityUisssUc InitEntitySprite
 * @symbol __5PieceUissiiii InitDebrisParticleEntity
 * @symbol _vt.5Piece D_80010A48
 */
#include "game.hh"
struct Piece : Entity {
    s32 vx, vy, gravity;                    /* 100, 104, 108 */
    void Tick() asm("DebrisParticleTickCallback");
    void Move() asm("DebrisParticlePhysicsTick");
    Piece(u32 image, s16 px, s16 py, s32 scale, s32 dx, s32 dy, s32 g);
    ~Piece();
};
Piece::Piece(u32 image, s16 px, s16 py, s32 scale, s32 dx, s32 dy, s32 g) : Entity(image, 3000, px, py, 0) {
    allocSize = 1100;
    vx = dx;
    vy = dy;
    gravity = g;
    if (vx == RANDOM_MOTION) vx = (rand() & 0x7FFF) * 32 - 0x60000;
    if (vy == RANDOM_MOTION) vy = -((rand() & 0x7FFF) * 16 + 0x20000);
    if (gravity == RANDOM_MOTION) gravity = (rand() & 0x1FFF) - 0x400;
    SetAnimationFrameIndex(this, rand() % 5);
    xf = 0;
    yf = 0;
    SetTick((TickFn)&Piece::Tick);
    SetRender((TickFn)&Piece::Move);
    SetSize(scale);
    scaleX = scale;
    scaleY = scale;
    SetXform((CoordFn)&Placed::ScaleX);
    SetYform((CoordFn)&Placed::ScaleY);
    gravity = gravity * scale >> 16;
}
