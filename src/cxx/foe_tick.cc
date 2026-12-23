/*
 * What every plain enemy does each frame.
 */
#include "enemy.hh"
#include "events.hh"
void Enemy::Tick() {
    EntityUpdateCallback(this);
    if (harm != 2) CollisionCheckWrapper(this, 2, EV_HURT, harm);
    if (hit) {
        LetGo();
        FreeSpawn();
        Remove();
        gone = 1;
        Explode(0, -0x14);
    }
    CheckCollectibleOffscreen(this);
}
