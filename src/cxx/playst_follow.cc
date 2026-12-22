/*
 * @const FinnSubState_AnimateAndQueueIdle D_800A5F6C
 * @const FinnSubState_FaceRightAndAnimate D_800A5F74
 */
#include "game.hh"

/* Trails behind another entity (Follower::leader). */
struct Follower : Entity {
    Entity *leader; s32 vx, vy; u8 still, show, shown, quiet;
    void Animate() asm("FinnSubState_AnimateAndQueueIdle");
    void Turn() asm("FinnSubState_FaceRightAndAnimate");
    void Idle() asm("FinnSubentityFollowWithDistanceCheck");
};
static inline s32 Sum(s32 a, s16 b) { return a + b; }
extern "C" void SetAnimationActive(Entity *e, s32 on);
extern "C" void EntityTick_FollowPlayerWithInterpolation(Follower *e) {
    if (e->show) {
        if (!e->shown) {
            SetAnimationActive(e, 1);
            e->ctx->visible = 1;
            e->shown = 1;
            if (!e->quiet) EntitySetState(e, (TickFn)&Follower::Animate);
        }
    } else if (e->shown) {
        SetAnimationActive(e, 0);
        e->ctx->visible = 0;
        e->shown = 0;
    }
    s32 f = e->leader->flipX; s32 g = e->flipX; if (g != f) EntitySetState(e, (TickFn)&Follower::Turn);
    s32 off = e->leader->flipX ? 0x14 : -0x14;
    s16 tx = e->leader->X() + off;
    s32 oy = (u16)e->leader->Box().t; s16 ty = e->leader->Y() + oy - 10;
    e->vx = (tx - e->x) << 13;
    e->vy = (ty - e->y) << 13;
    if (tx == e->x && ty == e->y && e->vy == 0 && e->vx == 0) e->still++;
    else e->still = 0;
    if (e->still >= 6) e->SetTick((TickFn)&Follower::Idle);
    s32 nx = (e->x << 16) + e->xf, ny = (e->y << 16) + e->yf;
    nx += e->vx;
    ny += e->vy;
    e->x = nx >> 16;
    e->y = ny >> 16;
    e->xf = nx;
    e->yf = ny;
    e->baseScaleY = e->baseScaleX = e->leader->baseScaleX;
    s32 s = e->leader->scaleX;
    if (s != e->scaleX) {
        e->x = Unscale(e->WorldX(), s);
        e->y = Unscale(e->WorldY(), s);
    }
    e->PlainScaleX() = s;
    e->PlainScaleY() = s;
    EntityUpdateCallback(e);
}
