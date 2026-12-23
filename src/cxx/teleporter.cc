/*
 * @symbol __6EntityUisssUc           InitEntitySprite
 * @symbol __6EntityPUisss            InitEntityWithSprite
 * @symbol __12TeleporterInP8SpawnDef InitTriggerZoneEntity
 * @symbol _vt.12TeleporterIn         D_800110A8
 */
#include "player.hh"
#include "object.hh"

extern "C" {
extern u32 teleporterSprites[] asm("D_8009B6A4"), curlySignSprites[] asm("D_8009B6CC"), sign1970Sprites[] asm("D_8009B6D8");
}
TeleporterIn::TeleporterIn(SpawnDef *s) : Entity(teleporterSprites, 0x3CA, s->x, s->y - 1) {
    allocSize = 900;
    spawn = s;
    SetTick((TickFn)&TeleporterIn::Tick);
    UseWorldScale();
    u8 dark = 0, red = 0;
    u32 zone;
    s32 value;
    size = g_pGameState->subject->baseScaleX;
    flashed = 0;
    faded = 0;
    if (g_pGameState->FindZone(WorldX(), WorldY() + 16, &zone, &value)) {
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
        sign = new Entity(curlySignSprites, 0x3CB, s->x, s->y - 1);
        sign->UseWorldScale();
        g_pGameState->Add(sign);
    } else if (spawn->type == 0x69) {
        ctx->SetColour(0x40, 0x40, 0x60);
        sign = new Entity(sign1970Sprites, 0x3CB, s->x, s->y - 1);
        sign->UseWorldScale();
        g_pGameState->Add(sign);
    }
}
