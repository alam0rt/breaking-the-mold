/*
 * Setting up a pickup that may follow a path.
 */
#include "game.hh"
#define FRAMES (((u32 *)g_pGameState)[0x10C / 4])
struct PathPickup : Entity {
    SpawnDef *spawn; Point home; Point *points; s16 count, time; u8 p110[0xC], phase, p11D, p11E; /* 100 .. 11C */
    void Tick() asm("DecorEntityTickWithOffscreenCheck");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityCollisionHandler_SpecialTrigger");
    void Follow() asm("EntityTick_PathFollowUpdate");
    void Setup(SpawnDef *s, u8 still) asm("InitPathFollowingDecorEntity");
};
extern "C" {
void GetEntitySpawnData(GameState *gs, u16 id, void *data, void *count);
void InterpolateTimedPathPosition(s16 *time, Point *out, Point *path, s16 count, s16 ticks);
void UpdateDecorEntityTriggerColors(Entity *e);
}
void PathPickup::Setup(SpawnDef *s, u8 still) {
    p11E = 0;
    SetupEntityScaleCallbacks(this);
    spawn = s;
    SetTick((TickFn)&PathPickup::Tick);
    SetEvent((EventFn)&PathPickup::OnEvent);
    p11D = 0;
    mask = 0x20;
    phase = FRAMES & 3;
    home.x = x;
    home.y = y;
    u16 path = 0;
    if (!still && spawn) path = spawn->group;
    if (path) {
        SetRender((TickFn)&PathPickup::Follow);
        GetEntitySpawnData(g_pGameState, path, &points, &count);
        if (count) {
            Point at;
            time = FRAMES % (count * 8);
            InterpolateTimedPathPosition(&time, &at, points, count, 8);
            x = home.x + at.x;
            y = home.y + at.y;
        } else path = 0;
    }
    if (!path) {
        x = home.x;
        y = home.y;
        points = 0;
    }
    UpdateDecorEntityTriggerColors(this);
}
