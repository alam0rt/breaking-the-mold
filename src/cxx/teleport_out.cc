/*
 * The teleporter taking the player away: shrink, flash, fade, next stage.
 *
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 * @symbol __11FadeOverlay            CreateFadeOverlayEntity
 */
#include "game.hh"
#include "asset_names.hh"
#include "object.hh"
#define NEXT_MODE (((u8 *)g_pGameState)[0x148])
void TeleporterIn::LeaveTick() {
    if (left) {
        left--;
        if (left <= 32) {
            if (!faded) {
                g_pGameState->canPause = 0;
                AddToZOrderList(g_pGameState, new FadeOverlay);
                faded = 1;
            }
        } else if (left <= 48) {
            if (!flashed) {
                Point pos;
                pos.x = x;
                pos.y = y;
                Particle *flash = new Particle(SPR_FX_EXIT_DISAPPEAR, pos, flipX, size, 0x3D4, 0);
                flash->ctx->SetBlend(1);
                AddEntityToSortedRenderList(g_pGameState, flash);
                flashed = 1;
            }
        } else if (left <= 77) SetSize((left - 48) * (size / 30));
    } else {
        u8 mode = spawn->group;
        NEXT_MODE = mode;
    }
    if (sign) sign->SetSize(baseScaleX);
    EntityUpdateCallback(this);
}
