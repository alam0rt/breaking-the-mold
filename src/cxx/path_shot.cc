/*
 * A shot that flies along a recorded path, and ends the scene when it lands.
 */
#include "game.hh"
#include "events.hh"
struct PathShot : Entity {
    s16 startX, startY, time;               /* 100, 102, 104 */
    void Tick() asm("BouncingProjectileTick");
};
extern "C" {
extern u8 D_8009BF28[];
void InterpolateTimedPathPosition(s16 *time, Point *out, void *path, s32 points, s32 rate);
}
void PathShot::Tick() {
    Point at;
    InterpolateTimedPathPosition(&time, &at, D_8009BF28, 0x3D, 2);
    if (flipX) x = startX - at.x;
    else x = startX + at.x;
    y = startY + at.y;
    time++;
    if (time >> 1 == 60) {
        g_pGameState->Send(EV_GAME, 0, this);
        g_pGameState->subject->Send(EV_GONE, 0, this);
    }
}
