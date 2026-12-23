/*
 * A shot that lasts a set time, or until it leaves the screen or hits.
 */
#include "game.hh"
struct TimedShot : Entity {
    u8 p100[0xA]; s16 left;                 /* 10A */
    void Tick() asm("JoeHeadJoeTickWithTimer");
};
void TimedShot::Tick() {
    EntityUpdateCallback(this);
    if (--left == 0) g_pGameState->Send(3, 0, this);
    else if (IsEntityOffScreen(this)) g_pGameState->Send(3, 0, this);
    else if (CollisionCheckWrapper(this, 2, 0x1000, 1)) g_pGameState->Send(3, 0, this);
}
