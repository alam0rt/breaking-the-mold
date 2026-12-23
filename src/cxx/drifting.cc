/*
 * Something that follows a path while it drifts to the right.
 *
 * @symbol __6SplashssUs InitSimpleParameterEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
extern "C" void InterpolateTimedPathPosition(s16 *time, Point *out, Point *path, s16 count, s16 ticks);
struct Splash : Entity { s32 p100; s16 p104, p106; Splash(s16 px, s16 py, u16 kind); };
/* Follows a path while drifting right, and splashes into zone 0x2B. */
struct Drifting : Entity {
    Point home; Point *points; s16 count, time; u8 inside; /* 100 .. 10C */
    void Tick() asm("EntityPathFollowerWithTriggerZone");
};
void Drifting::Tick() {
    home.x = home.x + 5;
    time = time + 1;
    Point at;
    InterpolateTimedPathPosition(&time, &at, points, count, 8);
    x = home.x + at.x;
    y = home.y + at.y;
    if (time >> 3 == count - 1) g_pGameState->Send(EV_GAME, 0, this);
    u32 zone; s32 arg;
    if (CheckTriggerZoneCollision(g_pGameState, WorldX(), WorldY(), &zone, &arg) && zone == 0x2B) {
        if (!inside) {
            PlayEntityPositionSound(this, FX_SKULL_BOMBER_DROP);
            AddEntityToSortedRenderList(g_pGameState, new Splash(x, y, 5));
            inside = 1;
        }
    } else inside = 0;
}
