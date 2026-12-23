/*
 * A shot that flies along a recorded path, and ends the scene when it lands.
 */
#include "player.hh"
#include "events.hh"
#include "shot.hh"
extern "C" {
extern Point D_8009BF28[];                  /* the way it flies */
}
void SlideShot::Move() {
    Point at;
    InterpolateTimedPathPosition(&step, &at, D_8009BF28, 0x3D, 2);
    if (flipX) x = homeX - at.x;
    else x = homeX + at.x;
    y = homeY + at.y;
    step++;
    if (step >> 1 == 60) {
        g_pGameState->Send(EV_REMOVE, 0, this);
        g_pGameState->subject->Send(EV_GONE, 0, this);
    }
}
