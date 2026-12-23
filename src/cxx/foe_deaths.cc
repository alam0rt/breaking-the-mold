/*
 * How a dog, a boss's helper and a shot go away once they have been hit.
 *
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 * @const BadDogState_Bite D_800A5CA8
 */
#include "enemy.hh"
#include "asset_names.hh"
#include "events.hh"
struct Dog : Foe {
    u8 p10C[8], left, before;               /* 114 */
    void Chase() asm("HomingMissileTrackTarget");
    s32 OnHit(u16 ev, s32 arg, Entity *from) asm("EntityEventHandlerWalk");
    void Hop() asm("BadDogState_Idle");
    void Done() asm("BadDogState_Bite");
    void ShotTick() asm("EntityTick_WithParticleSpawn");
};
void Dog::Hop() {
    SetRender((TickFn)&Dog::Chase);
    before = left;
    left -= 4;
    if (left) {
        SetEvent((EventFn)&Dog::OnHit);
        SetEntitySpriteId(this, SPR_BAD_DOG_IDLE, 1);
    } else {
        LetGo();
        Remove();
        Puff(SPR_FX_EXPLODE_NORMAL, 5);
    }
}
void Dog::ShotTick() {
    if (before && --before == 0) EntitySetState(this, (TickFn)&Dog::Done);
    EntityUpdateCallback(this);
    CollisionCheckWrapper(this, 2, EV_HURT, 0);
    if (hit) {
        LetGo();
        Remove();
        Puff(SPR_FX_EXPLODE_NORMAL, 20);
    }
}
struct Helper : Foe {
    u8 harm;                                /* 10C */
    void Tick() asm("EnemyUpdateWithCollisionAndDeath");
};
void Helper::Tick() {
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
