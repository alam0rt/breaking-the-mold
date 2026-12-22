/*
 * Sends a piece of scenery across the screen to a given place.
 */
#include "game.hh"
static inline s32 CamY(GameState *g) { return g->camY; }
struct FlyingDecor : Entity {
    u8 p100[0x10]; Point goal, start; u8 right, down; s16 step; /* 110 .. 11A */
    void Move() asm("EntityTick_EasedMovementInterpolation");
    void Burst() asm("SpawnDecorParticleEffect");
    s16 PlainX(s16 v) asm("GetWorldPositionX");
    s16 PlainY(s16 v) asm("GetWorldPositionY");
    void FlyTo(s16 tx, s16 ty, u8 burst) asm("InitDecorEntityWithScreenOffset");
};
void FlyingDecor::FlyTo(s16 tx, s16 ty, u8 burst) {
    if (burst) Burst();
    mask = 0x10;
    ChangeRenderZOrder(g_pGameState, ctx, 0x2706);
    goal.x = tx;
    goal.y = ty;
    x = WorldX() - g_pGameState->CamX();
    y = WorldY() - CamY(g_pGameState);
    SetXform((CoordFn)&FlyingDecor::PlainX);
    SetYform((CoordFn)&FlyingDecor::PlainY);
    start.x = x;
    start.y = y;
    if (goal.x > x) right = 0;
    else right = 1;
    if (goal.y > y) down = 0;
    else down = 1;
    step = 0;
    SetRender((TickFn)&FlyingDecor::Move);
    SetTick((TickFn)&Entity::Update);
}
