/*
 * Two copies of the player: one fades in place, the other drifts up.
 *
 * @symbol __5SparkP6Entity InitPlayerSparkParticle
 * @symbol __5GhostP6Entity      InitPlayerDeathParticle
 * @symbol __10AfterimageP6Entity CreatePlayerParticleEntity
 * @symbol _vt.5Spark D_800109B0
 * @symbol _vt.5Ghost      D_800109D0
 */
#include "game.hh"
#include "events.hh"
#include "effects.hh"
Ghost::Ghost(Entity *of) : Afterimage(of) {
    shade = 0x40;
    SetTick((TickFn)&Ghost::Tick);
    ctx->SetBlend(1);
}
void Ghost::Tick() {
    if (life && --life == 0) g_pGameState->Send(EV_GAME, 0, (Entity *)this);
    if (shade) shade -= 2;
    ctx->SetColour(shade, shade, shade);
}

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
