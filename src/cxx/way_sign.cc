/*
 * Setting up a platform: its path, if it has one, and its colour.
 */
#include "game.hh"
#include "platform.hh"
void Platform::Setup(u16 way, u8 push, u8 hurt) {
    allocSize = 900;
    mask = 8;
    p70 = 0;
    pushes = push;
    hurts = hurt;
    SetTick((TickFn)&Platform::Tick);
    SetEvent((EventFn)&Platform::OnEvent);
    ctx->SetBlend(1);
    if (g_pGameState->worldScale == 0xC000 && !((GetLevelFlags(&g_pGameState->level) >> 11) & 1)) SetupEntityScaleCallbacks(this);
    path = way;
    rate = 8;
    squash = 0;
    riseY = 0;
    closed = 0;
    home.x = x;
    home.y = y;
    if (path) {
        GetEntitySpawnData(g_pGameState, path, &points, &count);
        if (count) {
            SetRender((TickFn)&Platform::MoveTimed);
            along = g_pGameState->frame % (count * rate);
            Point at;
            InterpolateTimedPathPosition(&along, &at, points, count, rate);
            x = home.x + at.x;
            y = home.y + at.y;
        } else path = 0;
        if (points[count - 1].x == points[0].x && points[count - 1].y == points[0].y) {
            closed = 1;
            count--;
        }
    }
    if (path == 0) {
        x = home.x;
        y = home.y;
        points = 0;
        count = 0;
    }
    beam = 0;
    Tint(g_pGameState->tint1[0], g_pGameState->tint1[1], g_pGameState->tint1[2]);
    TakeZoneColour();
}
