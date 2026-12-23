/*
 * The Sno-Blo: which way it starts, and whether it is a frozen one, comes
 * from its type.
 *
 * @switch InitSnoBloEnemy jtbl_80010FFC
 * @symbol __6EntityPUisss     InitEntityWithSprite
 * @symbol __6SnoBloP8SpawnDef InitSnoBloEnemy
 * @symbol _vt.5Enemy          D_80010DE4
 * @symbol _vt.6SnoBlo         D_80010D44
 * @const StartAnimSequence3A D_800A5A98
 * @const StartAnimSequence3B D_800A5AA0
 * @const StartAnimSequence9Frames D_800A5AA8
 */
#include "game.hh"
#include "enemy.hh"
extern "C" {
extern u32 snoBloSprites[] asm("D_8009B508");
}
inline Enemy::Enemy(SpawnDef *s, u32 *images) : Entity(images, 0x3CA, s->x, s->y - 1) { Setup(s); }
SnoBlo::SnoBlo(SpawnDef *s) : Enemy(s, snoBloSprites) {
    hasDebris = 1;
    frozen = 0;
    switch (spawn->type) {
    case 0x2A:
        SetState((TickFn)&SnoBlo::ShootA);
        break;
    case 0x2B:
        SetState((TickFn)&SnoBlo::ShootB);
        break;
    case 0x2C:
        SetState((TickFn)&SnoBlo::ShootC);
        break;
    case 0x35:
        frozen = 1;
        SetState((TickFn)&SnoBlo::ShootA);
        break;
    case 0x36:
        frozen = 1;
        SetState((TickFn)&SnoBlo::ShootB);
        break;
    case 0x3C:
        SetFlipX(1);
        /* and then the same */
    case 0x37:
        frozen = 1;
        SetState((TickFn)&SnoBlo::ShootC);
        break;
    }
    if (frozen) {
        ctx->SetColour(0x4B, 0x80, 0xFF);
        TakeZoneColour();
    }
    StandOnFloor();
}
