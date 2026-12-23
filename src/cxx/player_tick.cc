/*
 * What the player does every frame, whatever its state.
 *
 * @symbol __4HaloP6Entity        CreateHaloEntity
 * @symbol __10PlayerBirdP6Player CreateYellowBirdEntity
 * @symbol __10AfterimageP6Entity CreatePlayerParticleEntity
 * @const PlayerStateInit_DebugCamera D_800A5D90
 * @const PlayerState_DeathStart D_800A5D98
 */
#include "player.hh"
#include "asset_names.hh"
#include "effects.hh"
#include "player_parts.hh"

extern "C" {
extern u16 g_GameFlags;
}


static inline s16 Clamp(s16 v) {
    if (v > 0xFF) v = 0xFF;
    else if (v < 0) v = 0;
    return v;
}

void Player::Tick() {
    if ((g_GameFlags & 1) && spriteId != SPR_KLAY_DIE_FALL) SetState((TickFn)&Player::DebugCamera);
    if (input) (this->*(input))();
    Update();
    if (tiny) {
        bx0 = -5;
        by0 = -10;
        bx1 = 10;
        by1 = 10;
    }
    push = 0;
    driftY = 0;
    if (!g_pGameState->worldFrozen) {
        CheckTiles();
        if (invuln) invuln--;
        if (phartHeadTimer && --phartHeadTimer == 0) {
            Play(FX_KLAY_BOINK);
            ctx->seeThrough = 0;
            ctx->ghost = 0;
            paletteChanged = 1;
            SetTint(savedR, savedG, savedB);
            if (headBody) {
                headBody->ctx->visible = 0;
                g_pGameState->Remove(headBody);
                headBody = 0;
            }
        }
        if (mustDie) {
            mustDie = 0;
            SetState((TickFn)&Player::StartDying);
        }
        if (!halo) {
            if (g_pPlayerState->powerups & HAS_HALO) {
                halo = new Halo(this);
                Play(FX_PICKUP_SHIELD);
                halo->star->size = 32;
                g_pGameState->AddTicking(halo);
                g_pGameState->AddDrawing(halo->star);
            }
        } else if (!(g_pPlayerState->powerups & HAS_HALO)) {
            halo->done = 1;
            halo = 0;
        }
        if (!bird) {
            if (g_pPlayerState->powerups & HAS_BIRD) {
                bird = new PlayerBird(this);
                g_pGameState->AddTicking(bird);
                g_pGameState->AddDrawing(bird->ctx);
            }
        } else if (!(g_pPlayerState->powerups & HAS_BIRD)) {
            g_pGameState->RemoveTicking(bird);
            g_pGameState->RemoveDrawing(bird->ctx);
            delete bird;
            bird = 0;
        }
    }
    /* Grow or shrink towards the size the level asks for. */
    if (!dying) {
        if (tiny) {
            if (baseScaleX > 0x4000) SetSize(baseScaleX - 0x1000);
        } else if (g_pPlayerState->small) {
            if (baseScaleX > 0x8000) SetSize(baseScaleX - 0x1000);
        } else if (g_pGameState->worldScale == 0x10000) {
            if (baseScaleX < 0x10000) SetSize(baseScaleX + 0x1000);
        }
    }
    /* Flash while invulnerable; stay green without a body. */
    if (tintHold) tintHold--;
    else if (invuln) {
        s16 r, g, b;
        s16 pulse = ((g_pGameState->frame & 3) << 5) - 0x30;
        if (phartHeadTimer) {
            ctx->ghost = 1;
            r = pulse + 0x20;
            g = pulse + 0x60;
            b = pulse + 0x30;
        } else {
            ctx->ghost = 0;
            r = savedR + pulse;
            g = savedG + pulse;
            b = savedB + pulse;
        }
        if (r > 0xFF) r = 0xFF; else if (r < 0) r = 0;
        if (g > 0xFF) g = 0xFF; else if (g < 0) g = 0;
        if (b > 0xFF) b = 0xFF; else if (b < 0) b = 0;
        SetTint(r, g, b);
    } else if (phartHeadTimer) {
        ctx->ghost = 1;
        SetTint(0x20, 0x60, 0x30);
    } else {
        ctx->ghost = 0;
        SetTint(savedR, savedG, savedB);
    }
    if (afterimages && !(g_pGameState->frame & 7)) {
        Afterimage *copy = new Afterimage(this);
        g_pGameState->AddTicking(copy);
        g_pGameState->AddDrawing(copy->ctx);
    }
}
