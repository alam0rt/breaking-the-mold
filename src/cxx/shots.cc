#include "game.hh"

extern "C" {
void JoeHeadJoeClearChildFlag(Entity *e) {
    e->ctx->visible = 0;
    g_pGameState->Send(3, 0, e);
}
void JoeHeadJoeState_HideAndNotifyGameState(Entity *e) {
    e->ctx->visible = 0;
    g_pGameState->Send(3, 0, e);
}
void EntityTickCollisionNotify(Entity *e) {
    EntityUpdateCallback(e);
    if (CollisionCheckWrapper(e, 2, 0x1000, 1)) g_pGameState->Send(3, 0, e);
}
void ProjectileEntityTick(Entity *e) {
    EntityUpdateCallback(e);
    if (IsEntityOffScreen(e)) g_pGameState->Send(3, 0, e);
    CollisionCheckWrapper(e, 2, 0x1000, 1);
}
}

struct LimitedShot : Entity { u8 linger, p101[5]; u16 life; u8 dead; }; /* 100, 106, 108 */
struct MovingShot : Entity { s32 vx, vy; };                 /* 100, 104: 16.16 */

extern "C" void ChangeRenderZOrder(GameState *gs, void *ctx, s32 z);

extern "C" {
void ProjectileTickWithLifetime(LimitedShot *e) {
    EntityUpdateCallback(e);
    if (CollisionCheckWrapper(e, 4, 0x1002, 0)) e->dead = 1;
    if (--e->life == 0) e->dead = 1;
    if (e->dead && !e->linger) g_pGameState->Send(3, 0, e);
}

void ProjectileApplyVelocity(MovingShot *e) {
    s32 nx = (e->x << 16) + e->xf, ny = (e->y << 16) + e->yf;
    nx += e->vx;
    ny += e->vy;
    e->x = nx >> 16;
    e->y = ny >> 16;
    if (EntityApplyMovementCallbacks(e, e->x, e->y)) g_pGameState->Send(3, 0, e);
    e->xf = nx;
    e->yf = ny;
}

s32 ProjectileZOrderCallback(Entity *e, u16 ev, s32 arg, Entity *from) {
    if (ev == 1) switch (arg) {
        case 0x24315A00:
            ChangeRenderZOrder(g_pGameState, e->ctx, 0x3E7);
            break;
        case 0x291E04:
            ChangeRenderZOrder(g_pGameState, e->ctx, 0x3E9);
            break;
    }
    return 0;
}
}
