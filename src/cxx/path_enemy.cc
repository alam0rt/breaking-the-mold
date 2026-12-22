/*
 * Enemies that follow a path from the level data.
 *
 * @symbol __6EntityPUisss InitEntityWithSprite
 * @symbol __9PathEnemyP8SpawnDefPUiUcUcUc InitPathFollowingEnemy
 * @symbol _vt.5Enemy D_80010DE4
 * @symbol _vt.9PathEnemy D_80010DA4
 */
#include "game.hh"
extern "C" {
void GetEntitySpawnData(GameState *gs, u16 id, void *data, void *count);
void InterpolateTimedPathPosition(s16 *time, Point *out, Point *path, s16 count, s16 ticks);
}
struct Enemy : Entity {
    SpawnDef *spawn;                        /* 100 */
    u8 p104[4]; Entity *attacker; u8 p10C, hasDebris, p10E[2]; /* 108, 10D */
    void Setup(SpawnDef *s) asm("InitCollectibleEntity");
    Enemy(SpawnDef *s, u32 *sprites) : Entity(sprites, 0x3CA, s->x, s->y - 1) { Setup(s); }
    ~Enemy();
};
struct PathEnemy : Enemy {
    Point home; Point *points; s16 count, time; u8 p11C, harm, stuns; u32 *sprites; u16 stunned; /* 110 .. 124 */
    s32 voice; u8 loops, turns;             /* 128, 12C */
    void Tick() asm("SoundEmitterTickCallback");
    void Follow() asm("EntityFollowPathWithWrapping");
    PathEnemy(SpawnDef *s, u32 *images, u8 hurts, u8 stun, u8 turn);
    ~PathEnemy();
};
PathEnemy::PathEnemy(SpawnDef *s, u32 *images, u8 hurts, u8 stun, u8 turn) : Enemy(s, images) {
    loops = 0;
    turns = turn;
    u16 type = spawn->type;
    if (type == 10) {
        voice = PlayEntityPositionSound(this, 0x7C108242);
        hasDebris = 1;
    } else if (type == 0x1B) {
        voice = PlayEntityPositionSound(this, 0x68009240);
        hasDebris = 1;
    } else if (type == 0x1A) {
        voice = PlayEntityPositionSound(this, 0x7C108244);
        hasDebris = 1;
    } else if (type == 0x54) voice = PlayEntityPositionSound(this, 0x42C11270);
    else if (type == 0x60) voice = PlayEntityPositionSound(this, 0xC2820C70);
    else voice = -1;
    SetTick((TickFn)&PathEnemy::Tick);
    sprites = images;
    harm = hurts;
    stuns = stun;
    home.x = x;
    home.y = y;
    ctx->SetBlend(1);
    stunned = 0;
    u16 path = spawn->group;
    if (path) {
        SetRender((TickFn)&PathEnemy::Follow);
        GetEntitySpawnData(g_pGameState, path, &points, &count);
        if (count) {
            time = g_pGameState->frame % (count << 3);
            Point at;
            InterpolateTimedPathPosition(&time, &at, points, count, 8);
            x = home.x + at.x;
            y = home.y + at.y;
        } else path = 0;
        if (points[count - 1].x == points[0].x && points[count - 1].y == points[0].y) {
            loops = 1;
            count--;
        }
    }
    if (path == 0) {
        x = home.x;
        y = home.y;
        points = 0;
    }
}
