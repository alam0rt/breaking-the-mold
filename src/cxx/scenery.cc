/*
 * A plain sprite from the level data that may hurt or push the player.
 */
#include "game.hh"
extern "C" u8 IsEntityOffScreen_EntityLoop(GameState *gs, void *info);
struct Scenery : Entity {
    SpawnDef *spawn; u8 p104[0xC], hurts, pushes, p112[2]; s32 push, p118; Entity *rider; /* 100, 110, 114, 11C */
    void Tick() asm("GenericSpriteEntityTickCallback");
};
void Scenery::Tick() {
    EntityUpdateCallback(this);
    if (hurts) CollisionCheckWrapper(this, 2, 0x1000, 1);
    else if (pushes) CollisionCheckWrapper(this, 2, 0x1007, push);
    s32 gone = 0;
    if (spawn && IsEntityOffScreen(this)) gone = IsEntityOffScreen_EntityLoop(g_pGameState, spawn) != 0;
    if (gone) {
        spawn->flags &= ~1;
        spawn = 0;
        g_pGameState->Send(3, 0, this);
        if (rider) {
            rider->Send(0x1009, 0, this);
            rider = 0;
        }
    }
}
