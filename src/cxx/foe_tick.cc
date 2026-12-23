/*
 * What every plain enemy does each frame.
 */
#include "enemy.hh"
#include "events.hh"
extern "C" { void CheckCollectibleOffscreen(Entity *e); void SpawnCollectibleParticles(Entity *e, s16 dx, s16 dy); }
struct PlainFoe : Foe {
    u8 harm;                                /* 10C: 2 = harmless */
    void Tick() asm("CollectibleTickCallback");
};
void PlainFoe::Tick() {
    EntityUpdateCallback(this);
    if (harm != 2) CollisionCheckWrapper(this, 2, EV_HURT, harm);
    if (hit) {
        LetGo();
        FreeSpawn();
        Remove();
        gone = 1;
        SpawnCollectibleParticles(this, 0, -0x14);
    }
    CheckCollectibleOffscreen(this);
}
