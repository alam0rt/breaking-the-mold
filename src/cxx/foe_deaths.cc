/*
 * How a dog, a boss's helper and a shot go away once they have been hit.
 *
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 * @const BadDogState_Bite D_800A5CA8
 */
#include "enemy.hh"
#include "asset_names.hh"
#include "events.hh"
#include "shot.hh"
#include "boss.hh"
void BadDog::Idle() {
    SetRender((TickFn)&BadDog::Chase);
    wait = nextWait;
    nextWait -= 4;
    if (nextWait) {
        SetEvent((EventFn)&BadDog::OnEvent);
        SetEntitySpriteId(this, SPR_BAD_DOG_IDLE, 1);
    } else {
        LetGo();
        Remove();
        Puff(SPR_FX_EXPLODE_NORMAL, 5);
    }
}
void BadDog::Tick() {
    if (wait && --wait == 0) EntitySetState(this, (TickFn)&BadDog::Bite);
    EntityUpdateCallback(this);
    CollisionCheckWrapper(this, 2, EV_HURT, 0);
    if (hit) {
        LetGo();
        Remove();
        Puff(SPR_FX_EXPLODE_NORMAL, 20);
    }
}
void ShrineyGuard::Tick() {
    EntityUpdateCallback(this);
    if (harm != 2) CollisionCheckWrapper(this, 2, EV_HURT, harm);
    if (hit) {
        LetGo();
        FreeSpawn();
        Remove();
        gone = 1;
        Puff(SPR_FX_EXPLODE_NORMAL, 20);
    }
}
