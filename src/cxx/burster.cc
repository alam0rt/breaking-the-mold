/*
 * An enemy that leaves something flying when it dies.
 *
 * @symbol __5Burstss InitProjectilePathEntity
 */
#include "enemy.hh"
struct Burst : Entity { u8 p100[4]; Burst(s16 px, s16 py); };
struct Burster : Foe {
    void BaseTick() asm("CollectibleTickCallback");
    void Tick() asm("InitEntityWithDeathSpawn");
};
void Burster::Tick() {
    BaseTick();
    if (hit && gone) AddEntityToSortedRenderList(g_pGameState, new Burst(ToWorldX(x - 8), ToWorldY(y - 28)));
}
