/*
 * The Sno-Blo: which way it starts, and whether it is a frozen one, comes
 * from its type.
 *
 * @switch InitSnoBloEnemy jtbl_80010FFC
 * @symbol __6EntityPUisss InitEntityWithSprite
 * @symbol __6SnoBloP8SpawnDef InitSnoBloEnemy
 * @symbol _vt.5Enemy D_80010DE4
 * @symbol _vt.6SnoBlo D_80010D44
 * @const StartAnimSequence3A D_800A5A98
 * @const StartAnimSequence3B D_800A5AA0
 * @const StartAnimSequence9Frames D_800A5AA8
 */
#include "game.hh"
extern "C" {
extern u32 D_8009B508[];
s16 CalcEntityYFromTileHeight(Entity *e, u8 tile, s16 x, s16 y);
void UpdateCollectibleTriggerZone(Entity *e);
}
struct Enemy : Entity {
    SpawnDef *spawn;                        /* 100 */
    u8 p104[2], hit, p107; Entity *attacker; u8 p10C, hasDebris, p10E[2]; /* 108, 10D */
    void Setup(SpawnDef *s) asm("InitCollectibleEntity");
    Enemy(SpawnDef *s, u32 *sprites) : Entity(sprites, 0x3CA, s->x, s->y - 1) { Setup(s); }
    void StandOnGround() {
        u8 tile = EntityApplyMovementCallbacks(this, x, y + 2);
        if (tile && tile < 0x3C) y = CalcEntityYFromTileHeight(this, tile, x, y + 2);
    }
    ~Enemy();
};
struct SnoBlo : Enemy {
    u8 frozen;                              /* 110 */
    void A() asm("StartAnimSequence3A");
    void B() asm("StartAnimSequence3B");
    void C() asm("StartAnimSequence9Frames");
    SnoBlo(SpawnDef *s);
    ~SnoBlo();
};
SnoBlo::SnoBlo(SpawnDef *s) : Enemy(s, D_8009B508) {
    hasDebris = 1;
    frozen = 0;
    switch (spawn->type) {
    case 0x2A:
        EntitySetState(this, (TickFn)&SnoBlo::A);
        break;
    case 0x2B:
        EntitySetState(this, (TickFn)&SnoBlo::B);
        break;
    case 0x2C:
        EntitySetState(this, (TickFn)&SnoBlo::C);
        break;
    case 0x35:
        frozen = 1;
        EntitySetState(this, (TickFn)&SnoBlo::A);
        break;
    case 0x36:
        frozen = 1;
        EntitySetState(this, (TickFn)&SnoBlo::B);
        break;
    case 0x3C:
        SetEntityFacingDirection(this, 1);
        /* and then the same */
    case 0x37:
        frozen = 1;
        EntitySetState(this, (TickFn)&SnoBlo::C);
        break;
    }
    if (frozen) {
        ctx->SetColour(0x4B, 0x80, 0xFF);
        UpdateCollectibleTriggerZone(this);
    }
    StandOnGround();
}
