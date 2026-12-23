/*
 * @const FinnSubState_AnimateAndQueueIdle D_800A5F6C
 * @const FinnSubState_FaceRightAndAnimate D_800A5F74
 */
#include "game.hh"
#include "player_parts.hh"

static inline s32 Sum(s32 a, s16 b) { return a + b; }
void PlayerBird::Chase() {
    if (show) {
        if (!shown) {
            SetAnimationActive(this, 1);
            ctx->visible = 1;
            shown = 1;
            if (!quiet) EntitySetState(this, (TickFn)&PlayerBird::Flap);
        }
    } else if (shown) {
        SetAnimationActive(this, 0);
        ctx->visible = 0;
        shown = 0;
    }
    s32 f = owner->flipX; s32 g = flipX; if (g != f) EntitySetState(this, (TickFn)&PlayerBird::Turn);
    s32 off = owner->flipX ? 0x14 : -0x14;
    s16 tx = owner->X() + off;
    s32 oy = (u16)owner->Box().t; s16 ty = owner->Y() + oy - 10;
    vx = (tx - x) << 13;
    vy = (ty - y) << 13;
    if (tx == x && ty == y && vy == 0 && vx == 0) still++;
    else still = 0;
    if (still >= 6) SetTick((TickFn)&PlayerBird::Near);
    s32 nx = (x << 16) + xf, ny = (y << 16) + yf;
    nx += vx;
    ny += vy;
    x = nx >> 16;
    y = ny >> 16;
    xf = nx;
    yf = ny;
    baseScaleY = baseScaleX = owner->baseScaleX;
    s32 s = owner->scaleX;
    if (s != scaleX) {
        x = Unscale(WorldX(), s);
        y = Unscale(WorldY(), s);
    }
    PlainScaleX() = s;
    PlainScaleY() = s;
    Update();
}
