/*
 * Sends a pickup across the screen to its place on the HUD.
 */
#include "game.hh"
#include "pickup.hh"
static inline s32 CamY(GameState *g) { return g->camY; }
void Pickup::FlyTo(s16 tx, s16 ty, u8 burst) {
    if (burst) Sparkle();
    mask = 0x10;
    ChangeRenderZOrder(g_pGameState, ctx, 0x2706);
    to.x = tx;
    to.y = ty;
    x = WorldX() - g_pGameState->CamX();
    y = WorldY() - CamY(g_pGameState);
    SetXform((CoordFn)&Pickup::PlainX);
    SetYform((CoordFn)&Pickup::PlainY);
    from.x = x;
    from.y = y;
    if (to.x > x) right = 0;
    else right = 1;
    if (to.y > y) down = 0;
    else down = 1;
    step = 0;
    SetRender((TickFn)&Pickup::Fly);
    SetTick((TickFn)&Entity::Update);
}
