/*
 * The teleporter taking the player away: shrink, flash, fade, next stage.
 *
 * @symbol __8ParticleUiG5PointUcisUc InitParticleEntity
 * @symbol __11FadeOverlay CreateFadeOverlayEntity
 */
#include "game.hh"
#include "asset_names.hh"
#define NEXT_MODE (((u8 *)g_pGameState)[0x148])
struct TeleportOut : Entity {
    SpawnDef *spawn; Entity *rider; s32 fullSize; u8 left, flashed, faded; /* 100, 104, 108, 10C */
    void Tick() asm("TeleporterActivateTickCallback");
};
void TeleportOut::Tick() {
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
                Particle *flash = new Particle(SPR_FX_EXIT_DISAPPEAR, pos, flipX, fullSize, 0x3D4, 0);
                flash->ctx->SetBlend(1);
                AddEntityToSortedRenderList(g_pGameState, flash);
                flashed = 1;
            }
        } else if (left <= 77) SetSize((left - 48) * (fullSize / 30));
    } else {
        u8 mode = spawn->group;
        NEXT_MODE = mode;
    }
    if (rider) rider->SetSize(baseScaleX);
    EntityUpdateCallback(this);
}
