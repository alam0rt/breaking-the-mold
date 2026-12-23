/*
 * Sends a pickup across the screen to its place on the HUD.
 */
#include "game.hh"
#include "pickup.hh"
void Pickup::FlyTo(s16 tx, s16 ty, u8 burst) {
    if (burst) Sparkle();
    mask = 0x10;
    g_pGameState->ChangeDepth(ctx, 0x2706);
    to.x = tx;
    to.y = ty;
    x = WorldX() - g_pGameState->CamX();
    y = WorldY() - g_pGameState->CamY();
    SetXform(&Placed::FixedX);
    SetYform(&Placed::FixedY);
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
