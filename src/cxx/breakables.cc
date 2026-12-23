/*
 * Things that burst when hit.
 *
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 * @symbol __9SmokeRingsssi InitScaledMenuEntityWithChild
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"

extern "C" {
void CheckCollectibleOffscreen(Entity *e);
void CalculateEntityScreenBounds(Entity *e);
}
/* Something thrown, or a small enemy: bursts when hit, gone when off screen. */
struct Breakable : Entity {
    SpawnDef *def; u8 p104[2], hit, dying;  /* 100, 106 */
    Entity *collider;                       /* 108 */
    /* Tell whoever holds us, free our place in the level, and tell the game. */
    void LetGo() {
        if (collider) collider->Send(EV_GONE, 0, this);
        if (def && (def->once & 1)) {
            def->flags &= ~1;
            def = 0;
        }
        g_pGameState->Send(EV_GAME, 0, this);
    }
};
struct SmokeRing : EntityBase { u8 p1C[0x10]; SmokeRing(s16 x, s16 y, s16 z, s32 scale); };
struct JoeShot : Breakable { u8 p10C[0xA], harmless, strong; };  /* 116, 117 */

extern "C" void JoeHeadJoeUpdateWithCollisionCheck(JoeShot *e) {
    EntityUpdateCallback(e);
    if (!e->harmless && CheckEntityBoxCollision(e, 2)) {
        Entity *player = g_pGameState->subject;
        CalculateEntityScreenBounds(e);
        if (e->strong || player->WorldY() - e->screen.t > 20) CollisionCheckWrapper(e, 2, EV_HURT, 1);
        else CollisionCheckWrapper(e, 2, EV_HURT, 2);
    }
    if (e->hit) {
        e->LetGo();
        e->dying = 1;
        Point pos;
        pos.x = e->x;
        pos.y = e->y - 20;
        Particle *burst = new Particle(SPR_FX_EXPLODE_NORMAL, pos, e->flipX, e->baseScaleX, 0x3D4, 0);
        burst->ctx->SetBlend(1);
        AddEntityToSortedRenderList(g_pGameState, burst);
        AddToZOrderList(g_pGameState, new SmokeRing(e->ToWorldX(pos.x), e->ToWorldY(pos.y), 0x3D3, e->baseScaleX));
    }
    CheckCollectibleOffscreen(e);
}

/* Harmless to touch at full size, dangerous to a shrunken player. */
extern "C" void CollectibleScaledTickCallback(Breakable *e) {
    u8 small = g_pGameState->subject->scaleX == 0x8000;
    if (small) e->mask = 4;
    else e->mask = 0;
    EntityUpdateCallback(e);
    if (small) {
        CollisionCheckWrapper(e, 2, EV_HURT, 0);
    } else if (CheckEntityBoxCollision(e, 2)) {
        e->LetGo();
        Point pos;
        pos.x = e->x;
        pos.y = e->y;
        AddEntityToSortedRenderList(g_pGameState, new Particle(SPR_SMALL_BIRD_SQUISH_01, pos, e->flipX, e->baseScaleX, 0x3D4, 0));
    }
    if (e->hit) {
        e->LetGo();
        Point pos;
        pos.x = e->x;
        pos.y = e->y - 10;
        AddEntityToSortedRenderList(g_pGameState, new Particle(SPR_SMALL_EXPLODE_01, pos, e->flipX, e->baseScaleX, 0x3D4, 0));
    }
    CheckCollectibleOffscreen(e);
}
