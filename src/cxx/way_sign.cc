/*
 * Something that can follow a path, takes the level's colour, and puts up a sign.
 */
#include "game.hh"
extern "C" {
void GetEntitySpawnData(GameState *gs, u16 id, void *data, void *count);
void InterpolateTimedPathPosition(s16 *time, Point *out, Point *path, s16 count, s16 ticks);
u16 GetLevelFlags(u8 *level);
void EntityCheckTriggerZone(Entity *e);
}
struct WaySign : Entity {
    u8 p100[4]; Point home; Point *points; s16 count, time; u8 p110, look, p112[2]; s32 p114; u8 loops, ticks, p11A, p11B; Entity *sign; u16 path; /* 104 .. 120 */
    void Tint(u8 r, u8 g, u8 b) { ctx->SetColour(r, g, b); }
    void Tick() asm("GenericSpriteEntityTickCallback");
    void Follow() asm("EntityTick_InterpolateTimedPath");
    s32 OnEvent(u16 ev, s32 arg, Entity *from) asm("EntityCollision_SpawnSwitchBlock");
    void Setup(u16 way, u8 a, u8 b) asm("GenericSpriteEntityInitCallback");
};
void WaySign::Setup(u16 way, u8 a, u8 b) {
    allocSize = 900;
    mask = 8;
    p70 = 0;
    look = a;
    p110 = b;
    SetTick((TickFn)&WaySign::Tick);
    SetEvent((EventFn)&WaySign::OnEvent);
    ctx->SetBlend(1);
    if (g_pGameState->worldScale == 0xC000 && !((GetLevelFlags(g_pGameState->level) >> 11) & 1)) SetupEntityScaleCallbacks(this);
    path = way;
    ticks = 8;
    p11A = 0;
    p114 = 0;
    loops = 0;
    home.x = x;
    home.y = y;
    if (path) {
        GetEntitySpawnData(g_pGameState, path, &points, &count);
        if (count) {
            SetRender((TickFn)&WaySign::Follow);
            time = g_pGameState->frame % (count * ticks);
            Point at;
            InterpolateTimedPathPosition(&time, &at, points, count, ticks);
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
        count = 0;
    }
    sign = 0;
    Tint(g_pGameState->tint1[0], g_pGameState->tint1[1], g_pGameState->tint1[2]);
    EntityCheckTriggerZone(this);
}
