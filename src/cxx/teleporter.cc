/*
 * @symbol __6EntityUisssUc           InitEntitySprite
 * @symbol __6EntityPUisss            InitEntityWithSprite
 * @symbol __12TeleporterInP8SpawnDef InitTriggerZoneEntity
 * @symbol _vt.12TeleporterIn         D_800110A8
 */
#include "game.hh"
#include "object.hh"

extern "C" {
extern u32 D_8009B6A4[], D_8009B6CC[], D_8009B6D8[];
void SetupEntityScaleCallbacks(Entity *e);
}
TeleporterIn::TeleporterIn(SpawnDef *s) : Entity(D_8009B6A4, 0x3CA, s->x, s->y - 1) {
    allocSize = 900;
    spawn = s;
    SetTick((TickFn)&TeleporterIn::Tick);
    SetupEntityScaleCallbacks(this);
    u8 dark = 0, red = 0;
    u32 zone;
    s32 value;
    size = g_pGameState->subject->baseScaleX;
    flashed = 0;
    faded = 0;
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
