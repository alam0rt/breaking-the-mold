/*
 * Enemies that follow a path from the level data.
 *
 * @symbol __6EntityPUisss InitEntityWithSprite
 * @symbol __9PathEnemyP8SpawnDefPUiUcUcUc InitPathFollowingEnemy
 * @symbol _vt.5Enemy D_80010DE4
 * @symbol _vt.9PathEnemy D_80010DA4
 */
#include "game.hh"
#include "asset_names.hh"
#include "events.hh"
#include "enemy.hh"
extern "C" {
void CheckCollectibleOffscreen(Entity *e);
void GetEntitySpawnData(GameState *gs, u16 id, void *data, void *count);
void InterpolateTimedPathPosition(s16 *time, Point *out, Point *path, s16 count, s16 ticks);
}
struct Enemy : Entity {
    FOE_FIELDS
    HARM_FIELDS
    void Setup(SpawnDef *s) asm("InitCollectibleEntity");
    Enemy(SpawnDef *s, u32 *sprites) : Entity(sprites, 0x3CA, s->x, s->y - 1) { Setup(s); }
    void Explode(s16 dx, s16 dy) asm("SpawnCollectibleParticles");
    ~Enemy();
};
struct PathEnemy : Enemy {
    FLYER_FIELDS
    void Tick() asm("SoundEmitterTickCallback");
    void Stunned() asm("SoundEmitterStunnedTickCallback");
    void Follow() asm("EntityFollowPathWithWrapping");
    PathEnemy(SpawnDef *s, u32 *images, u8 hurts, u8 stun, u8 turn);
    ~PathEnemy();
};
PathEnemy::PathEnemy(SpawnDef *s, u32 *pics, u8 hurts, u8 stun, u8 turn) : Enemy(s, pics) {
    closed = 0;
    turns = turn;
    u16 type = spawn->type;
    if (type == 10) {
        voice = PlayEntityPositionSound(this, FX_SKULL_FLY_01);
        hasDebris = 1;
    } else if (type == 0x1B) {
        voice = PlayEntityPositionSound(this, FX_SKULL_FLAP);
        hasDebris = 1;
    } else if (type == 0x1A) {
        voice = PlayEntityPositionSound(this, FX_SKULL_FLY_02);
        hasDebris = 1;
    } else if (type == 0x54) voice = PlayEntityPositionSound(this, FX_YNT_SWARM_01);
    else if (type == 0x60) voice = PlayEntityPositionSound(this, FX_YNT_FLY_01);
    else voice = -1;
    SetTick((TickFn)&PathEnemy::Tick);
    images = pics;
    touchHarm = hurts;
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
            along = g_pGameState->frame % (count << 3);
            Point at;
            InterpolateTimedPathPosition(&along, &at, points, count, 8);
            x = home.x + at.x;
            y = home.y + at.y;
        } else path = 0;
        if (points[count - 1].x == points[0].x && points[count - 1].y == points[0].y) {
            closed = 1;
            count--;
        }
    }
    if (path == 0) {
        x = home.x;
        y = home.y;
        points = 0;
    }
}
void PathEnemy::Tick() {
    UpdateEntitySoundPanning(this, voice);
    EntityUpdateCallback(this);
    CollisionCheckWrapper(this, 2, EV_HURT, touchHarm);
    if (hit) {
        if (!stuns) {
            if (attacker) attacker->Send(EV_GONE, 0, this);
            if (spawn && (spawn->once & 1)) {
                spawn->flags &= ~1;
                spawn = 0;
            }
            g_pGameState->Send(EV_GAME, 0, this);
        } else {
            StopSPUVoice(voice);
            voice = -1;
            if (points) SetRender(0);
            stunned = 300;
            SetEvent(0);
            SetTick((TickFn)&PathEnemy::Stunned);
            ctx->visible = 0;
        }
        Explode(0, -0x14);
    }
    CheckCollectibleOffscreen(this);
}
