/*
 * A copy of the player that drifts up and fades out.
 *
 * @symbol __5SparkP6Entity InitPlayerSparkParticle
 * @symbol __10AfterimageP6Entity CreatePlayerParticleEntity
 * @symbol _vt.5Spark D_800109B0
 */
#include "game.hh"
struct Afterimage : Placed {
    Entity *owner; u32 image; u8 life, solid, frame, p83, colour[3], p87; /* 78, 7C, 80 .. 84 */
    Afterimage(Entity *of);
    ~Afterimage();
};
struct Spark : Afterimage {
    void Tick() asm("ParticleMovementAndFadeTick");
    s16 PlainX(s16 v) asm("GetWorldPositionX");
    s16 PlainY(s16 v) asm("GetWorldPositionY");
    Spark(Entity *of);
    ~Spark();
};
Spark::Spark(Entity *of) : Afterimage(of) {
    SetTick((TickFn)&Spark::Tick);
    colour[0] = (g_pGameState->frame & 0x1F) + 0x20;
    colour[1] = (g_pGameState->frame & 0x3F) + 0x10;
    colour[2] = 0x40;
    solid = 0;
    ctx->SetF37(1);
    ctx->SetBlend(1);
    s16 sx = ScrollX();
    s16 sy = ScrollY();
    x = WorldX() - sx;
    y = WorldY() - sy;
    SetXform((CoordFn)&Spark::PlainX);
    SetYform((CoordFn)&Spark::PlainY);
    life = 30;
}
