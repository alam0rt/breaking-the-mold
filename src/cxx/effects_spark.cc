/*
 * Two copies of the player: one fades in place, the other drifts up.
 *
 * @symbol __5SparkP6Entity InitPlayerSparkParticle
 * @symbol __10FadingPartP6Entity InitPlayerDeathParticle
 * @symbol __10AfterimageP6Entity CreatePlayerParticleEntity
 * @symbol _vt.5Spark D_800109B0
 * @symbol _vt.10FadingPart D_800109D0
 */
#include "game.hh"
#include "events.hh"
struct Afterimage : Placed {
    Entity *owner; u32 image; u8 life, solid, frame, p83, colour[3], p87; /* 78, 7C, 80 .. 84 */
    Afterimage(Entity *of);
    ~Afterimage();
    void Flush() asm("UpdateAndUploadSpriteToVRAM");
};
struct FadingPart : Afterimage {
    FadingPart(Entity *of);
    ~FadingPart();
    void Tick() asm("EntityFadeOutTickCallback");
};
FadingPart::FadingPart(Entity *of) : Afterimage(of) {
    colour[0] = 0x40;
    SetTick((TickFn)&FadingPart::Tick);
    ctx->SetBlend(1);
}
void FadingPart::Tick() {
    if (life && --life == 0) g_pGameState->Send(EV_GAME, 0, (Entity *)this);
    if (colour[0]) colour[0] -= 2;
    ctx->SetColour(colour[0], colour[0], colour[0]);
}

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
    ctx->SetSeeThrough(1);
    ctx->SetBlend(1);
    s16 sx = ScrollX();
    s16 sy = ScrollY();
    x = WorldX() - sx;
    y = WorldY() - sy;
    SetXform((CoordFn)&Spark::PlainX);
    SetYform((CoordFn)&Spark::PlainY);
    life = 30;
}
