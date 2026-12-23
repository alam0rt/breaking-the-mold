/*
 * What Joe-Head-Joe and the small birds do each frame.
 *
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 * @symbol __9SmokeRingsssi           InitScaledMenuEntityWithChild
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "effects.hh"
#include "boss.hh"
#include "object.hh"


void JoeHeadJoe::Tick() {
    Update();
    if (!hurt && CheckEntityBoxCollision(this, 2)) {
        Entity *player = g_pGameState->subject;
        CalculateEntityScreenBounds(this);
        if (walking || player->WorldY() - screen.t > 20) CollisionCheckWrapper(this, 2, EV_HURT, 1);
        else CollisionCheckWrapper(this, 2, EV_HURT, 2);
    }
    if (hit) {
        LetGo();
        FreeSpawn();
        Remove();
        gone = 1;
        Point pos;
        pos.x = x;
        pos.y = y - 20;
        Particle *burst = new Particle(SPR_FX_EXPLODE_NORMAL, pos, flipX, baseScaleX, 0x3D4, 0);
        burst->ctx->SetBlend(1);
        AddEntityToSortedRenderList(g_pGameState, burst);
        AddToZOrderList(g_pGameState, new SmokeRing(ToWorldX(pos.x), ToWorldY(pos.y), 0x3D3, baseScaleX));
    }
    DropFarAway();
}

/* Harmless to touch at full size, dangerous to a shrunken player. */
void SmallBird::Tick() {
    u8 small = g_pGameState->subject->scaleX == 0x8000;
    if (small) mask = 4;
    else mask = 0;
    Update();
    if (small) {
        CollisionCheckWrapper(this, 2, EV_HURT, 0);
    } else if (CheckEntityBoxCollision(this, 2)) {
        LetGo();
        FreeSpawn();
        Remove();
        Point pos;
        pos.x = x;
        pos.y = y;
        AddEntityToSortedRenderList(g_pGameState, new Particle(SPR_SMALL_BIRD_SQUISH_01, pos, flipX, baseScaleX, 0x3D4, 0));
    }
    if (hit) {
        LetGo();
        FreeSpawn();
        Remove();
        Point pos;
        pos.x = x;
        pos.y = y - 10;
        AddEntityToSortedRenderList(g_pGameState, new Particle(SPR_SMALL_EXPLODE_01, pos, flipX, baseScaleX, 0x3D4, 0));
    }
    DropFarAway();
}
