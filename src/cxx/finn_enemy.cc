/*
 * An enemy in the Finn levels: only a small player can touch it safely.
 *
 * @symbol __8ParticleUiG5PointUciii InitParticleEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
extern "C" void CheckCollectibleOffscreen(Entity *e);
struct FinnEnemy : Entity {
    SpawnDef *spawn; u8 p104[2], hit, p107; Entity *attacker; /* 100, 106, 108 */
    void Tick() asm("CollectibleTickFinnMode");
};
void FinnEnemy::Tick() {
    u8 small = g_pGameState->subject->scaleX == 0x8000;
    if (small) mask = 4;
    else mask = 0;
    EntityUpdateCallback(this);
    if (small) CollisionCheckWrapper(this, 2, EV_HURT, 0);
    else if (CheckEntityBoxCollision(this, 2)) hit = 1;
    if (hit) {
        if (attacker) attacker->Send(EV_GONE, 0, this);
        if (spawn && (spawn->once & 1)) {
            spawn->flags &= ~1;
            spawn = 0;
        }
        g_pGameState->Send(EV_GAME, 0, this);
        Point pos;
        pos.x = x;
        pos.y = y - 10;
        AddEntityToSortedRenderList(g_pGameState, new Particle(SPR_SMALL_EXPLODE_01, pos, flipX, baseScaleX, 0x3D4, 0));
    }
    CheckCollectibleOffscreen(this);
}
