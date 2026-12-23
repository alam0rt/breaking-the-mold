/*
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "enemy.hh"
#include "shot.hh"

extern "C" void WalkerState_Idle(Entity *e);


extern "C" void WalkerState_IdleBob(Walker *e) {
    if (rand() & 1) e->SetEvent((EventFn)&Walker::OnBlinkEvent);
    else e->SetEvent((EventFn)&Walker::OnEvent);
    e->SetRender(0);
    e->SetTick((TickFn)&Walker::SparkleTimerTick);
    SetEntitySpriteId(e, e->images[4], 1);
}
s32 Walker::OnRunEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    if (ev == EV_ANIM_END && steps) {
        if (--steps == 0) ProcessQueue();
        else if (steps == 1) SetAnimationTargetFrameIndex(this, -1);
    }
    return result;
}
s32 Walker::OnLookEvent(u16 ev, s32 arg, Entity *from) {
    s32 result = TakeEvent(ev, from);
    if (ev == EV_ANIM_END) {
        if (steps) {
            if (--steps == 0) SetAnimationTargetFrameIndex(this, -1);
        } else {
            wait = (rand() & 0xF) + 8;
            WalkerState_Idle(this);
        }
    }
    return result;
}

extern "C" void CollectibleTickCallback(Entity *e);

/* phase: 0 fade in, 1 lit, 2 fade out, 3 dark */
void Walker::SparkleTick() {
    Tick();
    if (hot) {
        if (phase == 1) {
            if (--sparkWait == 0) {
                Point pos; s32 r = rand() & 0x1F; s16 px = x - 0x10; pos.x = px + r; pos.y = y - (rand() & 0x1F);
                Particle *q = new Particle(SPR_OBJECT_SPARKS, pos, flipX, baseScaleX, 0x3D4, 0);
                q->ctx->SetBlend(1);
                AddEntityToSortedRenderList(g_pGameState, q);
                sparkWait = (rand() & 7) + 4;
            }
        }
        if (phase == 0) heat += 0xC; else if (phase == 2) heat -= 0xC; else if (phase == 1) heat = 0xBF; else heat = 0;
        ctx->SetColour(heat + 0x40, 0x40, 0x40);
        if (--phaseLeft == 0) {
            if (phase == 0) { harm = 1; phase = 1; phaseLeft = 0x3C; }
            else if (phase == 1) { phase = 2; harm = 0; phaseLeft = 0xA; }
            else if (phase == 2) { phase = 3; phaseLeft = 0x1E; }
            else { phase = 0; phaseLeft = 0xA; }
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
