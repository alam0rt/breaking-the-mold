/*
 * The Eat Monkey leaves its ball flying when it dies.
 *
 * @symbol __10ThrownBallss InitProjectilePathEntity
 */
#include "enemy.hh"
void EatMonkey::EatTick() {
    Enemy::Tick();
    if (hit && gone) g_pGameState->Add(new ThrownBall(ToWorldX(x - 8), ToWorldY(y - 28)));
}
