/*
 * The bomber follows a path while it drifts to the right.
 *
 * @symbol __8FallShotsss InitSimpleParameterEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "shot.hh"
void PathHazard::Follow() {
    home.x = home.x + 5;
    along = along + 1;
    Point at;
    InterpolateTimedPathPosition(&along, &at, points, count, 8);
    x = home.x + at.x;
    y = home.y + at.y;
    if (along >> 3 == count - 1) g_pGameState->Send(EV_GAME, 0, this);
    u32 zone; s32 arg;
    if (CheckTriggerZoneCollision(g_pGameState, WorldX(), WorldY(), &zone, &arg) && zone == 0x2B) {
        if (!p10C) {
            PlayEntityPositionSound(this, FX_SKULL_BOMBER_DROP);
            AddEntityToSortedRenderList(g_pGameState, new FallShot(x, y, 5));
            p10C = 1;
        }
    } else p10C = 0;
}
