/*
 * Setting up a pickup that may follow a path.
 */
#include "game.hh"
#include "pickup.hh"
#define FRAMES (((u32 *)g_pGameState)[0x10C / 4])
void Pickup::Setup(SpawnDef *s, u8 still) {
    gone = 0;
    SetupEntityScaleCallbacks(this);
    spawn = s;
    SetTick((TickFn)&Pickup::Tick);
    SetEvent((EventFn)&Pickup::OnEvent);
    taken = 0;
    mask = 0x20;
    phase = FRAMES & 3;
    home.x = x;
    home.y = y;
    u16 path = 0;
    if (!still && spawn) path = spawn->group;
    if (path) {
        SetRender((TickFn)&Pickup::FollowPath);
        GetEntitySpawnData(g_pGameState, path, &points, &count);
        if (count) {
            Point at;
            along = FRAMES % (count * 8);
            InterpolateTimedPathPosition(&along, &at, points, count, 8);
            x = home.x + at.x;
            y = home.y + at.y;
        } else path = 0;
    }
    if (!path) {
        x = home.x;
        y = home.y;
        points = 0;
    }
    TakeZoneColour();
}
