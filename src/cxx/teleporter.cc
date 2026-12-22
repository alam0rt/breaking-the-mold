/*
 * @symbol __6EntityUisssUc       InitEntitySprite
 * @symbol __6EntityPUisss       InitEntityWithSprite
 * @symbol __10TeleporterP8SpawnDef InitTriggerZoneEntity
 * @symbol _vt.10Teleporter      D_800110A8
 */
#include "game.hh"

extern "C" {
extern u32 D_8009B6A4[], D_8009B6CC[], D_8009B6D8[];
void SetupEntityScaleCallbacks(Entity *e);
}
/* A doorway to somewhere else in the level. */
struct Teleporter : Entity {
    SpawnDef *spawn; Entity *sign; s32 playerSize; u8 p10C, p10D, p10E; /* 100 .. 10E */
    void Tick() asm("TeleporterTickCallback");
    Teleporter(SpawnDef *s);
    ~Teleporter();
};
Teleporter::Teleporter(SpawnDef *s) : Entity(D_8009B6A4, 0x3CA, s->x, s->y - 1) {
    allocSize = 900;
    spawn = s;
    SetTick((TickFn)&Teleporter::Tick);
    SetupEntityScaleCallbacks(this);
    u8 dark = 0, red = 0;
    u32 zone;
    s32 value;
    playerSize = g_pGameState->subject->baseScaleX;
    p10D = 0;
    p10E = 0;
    if (CheckTriggerZoneCollision(g_pGameState, WorldX(), WorldY() + 16, &zone, &value)) {
        switch (zone) {
        case 0x2C: dark = 1; break;
        case 0x2E: red = 1; break;
        }
    }
    sign = 0;
    if (red) ctx->SetColour(0x74, 0x24, 0x38);
    else if (dark) ctx->SetColour(0x38, 0x38, 0x60);
    if (spawn->type == 0x68) {
        ctx->SetColour(0x38, 0x38, 0x60);
        sign = new Entity(D_8009B6CC, 0x3CB, s->x, s->y - 1);
        SetupEntityScaleCallbacks(sign);
        AddEntityToSortedRenderList(g_pGameState, sign);
    } else if (spawn->type == 0x69) {
        ctx->SetColour(0x40, 0x40, 0x60);
        sign = new Entity(D_8009B6D8, 0x3CB, s->x, s->y - 1);
        SetupEntityScaleCallbacks(sign);
        AddEntityToSortedRenderList(g_pGameState, sign);
    }
}
