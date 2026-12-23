/*
 * The password carved into the end of a world: five symbols and the piece of
 * screen they are cut out of.
 *
 * @symbol __12PasswordSignP8SpawnDef    InitPasswordEntity
 * @symbol _vt.12PasswordSign D_80010B48
 * @symbol __7SignTopUiUissUc InitPasswordSymbolEntity
 * @symbol _vt.11VRAMOverlay D_80010B68
 * @symbol __6EntityUisssUc InitEntitySprite
 */
#include "game.hh"
#include "asset_names.hh"
#include "screen.hh"
#include "effects.hh"
extern "C" {
extern u32 signSpeeds[] asm("D_8009B3A0"), signSprites[] asm("D_8009B3B4");
}
inline VRAM_OVERLAY_CTOR
PasswordSign::PasswordSign(SpawnDef *s) : Entity(SPR_FLARE_DISC_6, 0x2BC, s->x, s->y - 1, 0) {
    ctx->SetColour(0x40, 0x40, 0x40);
    allocSize = 0x834;
    spawn = s;
    SetTick((TickFn)&PasswordSign::Tick);
    ctx->SetBlend(1);
    hit = 0;
    for (u8 i = 0; i < 5; i++) {
        parts[i] = new SignTop(signSprites[i], signSpeeds[i], x, y, i == 0);
        g_pGameState->Add(parts[i]);
    }
    overlay = new VRAMOverlay;
    g_pGameState->AddDrawing(overlay);
    dead = 0;
}
