/*
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "enemy.hh"

extern "C" void WalkerState_Idle(Entity *e);

struct Walker : Foe {
    HARM_FIELDS
    WALKER_FIELDS
    s32 OnEventRandomWalk(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWithRandomWalk");
    s32 OnEventWalk(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWalk");
    void IdleTick() asm("TimedSparkleCollectibleTick");
};

extern "C" {
void WalkerState_IdleBob(Walker *e) {
    if (rand() & 1) e->SetEvent((EventFn)&Walker::OnEventRandomWalk);
    else e->SetEvent((EventFn)&Walker::OnEventWalk);
    e->SetRender(0);
    e->SetTick((TickFn)&Walker::IdleTick);
    SetEntitySpriteId(e, e->images[4], 1);
}
s32 EntityEventHandler0x1001_1002_1008(Walker *e, u16 ev, s32 arg, Entity *from) {
    s32 result = e->TakeEvent(ev, from);
    if (ev == EV_ANIM_END && e->steps) {
        if (--e->steps == 0) EntityProcessCallbackQueue(e);
        else if (e->steps == 1) SetAnimationTargetFrameIndex(e, -1);
    }
    return result;
}
s32 EntityEventHandlerWithDelayedWalk(Walker *e, u16 ev, s32 arg, Entity *from) {
    s32 result = e->TakeEvent(ev, from);
    if (ev == EV_ANIM_END) {
        if (e->steps) {
            if (--e->steps == 0) SetAnimationTargetFrameIndex(e, -1);
        } else {
            e->wait = (rand() & 0xF) + 8;
            WalkerState_Idle(e);
        }
    }
    return result;
}
}

extern "C" void CollectibleTickCallback(Entity *e);

/* phase: 0 fade in, 1 lit, 2 fade out, 3 dark */
extern "C" void CollectibleSparkleTickCallback(Walker *e) {
    CollectibleTickCallback(e);
    if (e->hot) {
        if (e->phase == 1) {
            if (--e->sparkWait == 0) {
                Point pos; s32 r = rand() & 0x1F; s16 px = e->x - 0x10; pos.x = px + r; pos.y = e->y - (rand() & 0x1F);
                Particle *q = new Particle(SPR_OBJECT_SPARKS, pos, e->flipX, e->baseScaleX, 0x3D4, 0);
                q->ctx->SetBlend(1);
                AddEntityToSortedRenderList(g_pGameState, q);
                e->sparkWait = (rand() & 7) + 4;
            }
        }
        if (e->phase == 0) e->heat += 0xC; else if (e->phase == 2) e->heat -= 0xC; else if (e->phase == 1) e->heat = 0xBF; else e->heat = 0;
        e->ctx->SetColour(e->heat + 0x40, 0x40, 0x40);
        if (--e->phaseLeft == 0) {
            if (e->phase == 0) { e->harm = 1; e->phase = 1; e->phaseLeft = 0x3C; }
            else if (e->phase == 1) { e->phase = 2; e->harm = 0; e->phaseLeft = 0xA; }
            else if (e->phase == 2) { e->phase = 3; e->phaseLeft = 0x1E; }
            else { e->phase = 0; e->phaseLeft = 0xA; }
        }
    }
}

struct PathShot : Entity { u8 step; };      /* 100 */

extern "C" {
extern Point D_8009B634[];                  /* per-frame offsets */
void SpawnProjectileEntityDef(Entity *e);
void CalculateEntityRenderBounds(Entity *e, Rect *r);
}

extern "C" {

void ProjectilePathFollowerTick(PathShot *e) {
    e->x += D_8009B634[e->step].x;
    e->y += D_8009B634[e->step].y;
    if (++e->step >= 20) {
        SpawnProjectileEntityDef(e);
        g_pGameState->Send(EV_GAME, 0, e);
    }
}

s32 CheckEntityBehindCamera(Entity *e) {
    Rect r;
    CalculateEntityRenderBounds(e, &r);
    s16 cam;
    if (e->parallax == 0x10000) cam = g_pGameState->camX;
    else cam = (u32)(g_pGameState->camX * e->parallax) >> 16;
    return e->ToWorldX(r.r) - cam < -0x140;
}
}

/* The ground under a point: its tile's slope, in this entity's own scale. */
extern "C" s16 CalcEntityYFromTileHeight(Entity *e, u8 tile, s16 px, s16 py) {
    s16 wy = e->ToWorldY(py);
    s16 gy = (wy | 0xF) - GetSlopeHeightAtSubpixel(g_pGameState, tile, e->ToWorldX(px));
    gy = Unscale(gy, e->scaleY);
    if (e->scaleX == 0xC000 && ((gy & 3) == 1 || (gy & 3) == 2)) gy++;
    return gy;
}
