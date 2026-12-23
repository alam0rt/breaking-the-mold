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


extern "C" void JoeHeadJoeUpdateWithCollisionCheck(JoeHeadJoe *e) {
    EntityUpdateCallback(e);
    if (!e->hurt && CheckEntityBoxCollision(e, 2)) {
        Entity *player = g_pGameState->subject;
        CalculateEntityScreenBounds(e);
        if (e->walking || player->WorldY() - e->screen.t > 20) CollisionCheckWrapper(e, 2, EV_HURT, 1);
        else CollisionCheckWrapper(e, 2, EV_HURT, 2);
    }
    if (e->hit) {
        e->LetGo();
        e->FreeSpawn();
        e->Remove();
        e->gone = 1;
        Point pos;
        pos.x = e->x;
        pos.y = e->y - 20;
        Particle *burst = new Particle(SPR_FX_EXPLODE_NORMAL, pos, e->flipX, e->baseScaleX, 0x3D4, 0);
        burst->ctx->SetBlend(1);
        AddEntityToSortedRenderList(g_pGameState, burst);
        AddToZOrderList(g_pGameState, new SmokeRing(e->ToWorldX(pos.x), e->ToWorldY(pos.y), 0x3D3, e->baseScaleX));
    }
    e->DropFarAway();
}

/* Harmless to touch at full size, dangerous to a shrunken player. */
extern "C" void CollectibleScaledTickCallback(SmallBird *e) {
    u8 small = g_pGameState->subject->scaleX == 0x8000;
    if (small) e->mask = 4;
    else e->mask = 0;
    EntityUpdateCallback(e);
    if (small) {
        CollisionCheckWrapper(e, 2, EV_HURT, 0);
    } else if (CheckEntityBoxCollision(e, 2)) {
        e->LetGo();
        e->FreeSpawn();
        e->Remove();
        Point pos;
        pos.x = e->x;
        pos.y = e->y;
        AddEntityToSortedRenderList(g_pGameState, new Particle(SPR_SMALL_BIRD_SQUISH_01, pos, e->flipX, e->baseScaleX, 0x3D4, 0));
    }
    if (e->hit) {
        e->LetGo();
        e->FreeSpawn();
        e->Remove();
        Point pos;
        pos.x = e->x;
        pos.y = e->y - 10;
        AddEntityToSortedRenderList(g_pGameState, new Particle(SPR_SMALL_EXPLODE_01, pos, e->flipX, e->baseScaleX, 0x3D4, 0));
    }
    e->DropFarAway();
}
