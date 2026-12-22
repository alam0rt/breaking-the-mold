/*
 * How Joe-Head-Joe's ball falls and bounces.
 */
#include "game.hh"
struct BouncyBall : Entity {
    s32 vy, vx; u8 left;                    /* 100, 104, 108 */
    void Move() asm("JoeHeadJoeApplyPhysicsWithBounce");
};
void BouncyBall::Move() {
    vy += 0x5000;
    if (vy > 0x80000) vy = 0x80000;
    if (left == 1) {
        if (vx > -0x30000) {
            vx -= 0x5000;
            if (vx < -0x30000) vx = -0x30000;
        }
    } else if (vx < 0x30000) {
        vx += 0x5000;
        if (vx > 0x30000) vx = 0x30000;
    }
    u8 landed = 0;
    s32 fy = (y << 16) + yf;
    fy += vy;
    s32 fx = (x << 16) + xf;
    fx += vx;
    x = fx >> 16;
    y = fy >> 16;
    xf = fx;
    yf = fy;
    u8 tile = EntityApplyMovementCallbacks(this, x, y);
    if (IsSolid(tile)) {
        landed = 1;
        y = (y & 0xFFF0) - (GetSlopeHeightAtSubpixel(g_pGameState, tile, x) - 15);
    } else if (tile == 0x65) {
        landed = 1;
        y = (y & 0xFFF0) - 1;
    }
    if (landed) {
        vy -= 0x10000;
        if (vy < 0) vy = 0;
        vy = -vy;
    }
}
