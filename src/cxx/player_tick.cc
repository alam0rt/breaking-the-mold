/*
 * What the player does every frame, whatever its state.
 *
 * @symbol __10PlayerHaloP6Entity CreateHaloEntity
 * @symbol __10YellowBirdP6Entity CreateYellowBirdEntity
 * @symbol __10AfterimageP6Entity CreatePlayerParticleEntity
 * @const PlayerStateInit_DebugCamera D_800A5D90
 * @const PlayerState_DeathStart D_800A5D98
 */
#include "game.hh"
#include "asset_names.hh"

extern "C" {
extern u16 g_GameFlags;
void PlayerProcessTileCollision(Player *p);
void RemoveEntityFromAllLists(GameState *gs, Entity *e);
void AddToXPositionList(GameState *gs, Drawable *d);
}
struct PlayerHalo : EntityBase {
    u8 p1C[8]; struct Icon : Drawable { u8 p10[0x1D0], p1E0; } *icon; u8 p28[4], done, p2D[3];
    PlayerHalo(Entity *owner);
};
struct YellowBird : Entity { u8 p100[0x10]; YellowBird(Entity *owner); };
struct Afterimage : Placed { u8 p78[0xC]; Afterimage(Entity *owner); };

struct PlayerTick : Player {
    void DebugCamera() asm("PlayerStateInit_DebugCamera");
    void StartDying() asm("PlayerState_DeathStart");
    void SetTint(u8 r, u8 g, u8 b) {
        rgb[0] = r;
        rgb[1] = g;
        rgb[2] = b;
        ctx->SetColour(rgb[0], rgb[1], rgb[2]);
    }
    PlayerHalo *&Ring() { return *(PlayerHalo **)&halo; }
};

static inline s16 Clamp(s16 v) {
    if (v > 0xFF) v = 0xFF;
    else if (v < 0) v = 0;
    return v;
}

extern "C" void PlayerTickCallback(PlayerTick *p) {
    if ((g_GameFlags & 1) && p->spriteId != SPR_KLAY_DIE_FALL) EntitySetState(p, (TickFn)&PlayerTick::DebugCamera);
    if (p->input) (p->*(p->input))();
    p->Update();
    if (p->tiny) {
        p->bx0 = -5;
        p->by0 = -10;
        p->bx1 = 10;
        p->by1 = 10;
    }
    p->push = 0;
    p->driftY = 0;
    if (!g_pGameState->worldFrozen) {
        PlayerProcessTileCollision(p);
        if (p->invuln) p->invuln--;
        if (p->phartHeadTimer && --p->phartHeadTimer == 0) {
            PlayEntityPositionSound(p, FX_KLAY_BOINK);
            p->ctx->seeThrough = 0;
            p->ctx->ghost = 0;
            p->pF8 = 1;
            p->SetTint(p->savedR, p->savedG, p->savedB);
            if (p->headBody) {
                p->headBody->ctx->visible = 0;
                RemoveEntityFromAllLists(g_pGameState, p->headBody);
                p->headBody = 0;
            }
        }
        if (p->mustDie) {
            p->mustDie = 0;
            EntitySetState(p, (TickFn)&PlayerTick::StartDying);
        }
        if (!p->Ring()) {
            if (g_pPlayerState->powerups & 1) {
                p->Ring() = new PlayerHalo(p);
                PlayEntityPositionSound(p, FX_PICKUP_SHIELD);
                p->Ring()->icon->p1E0 = 32;
                AddToZOrderList(g_pGameState, p->Ring());
                AddToXPositionList(g_pGameState, p->Ring()->icon);
            }
        } else if (!(g_pPlayerState->powerups & 1)) {
            p->Ring()->done = 1;
            p->Ring() = 0;
        }
        if (!p->bird) {
            if (g_pPlayerState->powerups & 2) {
                p->bird = new YellowBird(p);
                AddToZOrderList(g_pGameState, p->bird);
                AddToXPositionList(g_pGameState, p->bird->ctx);
            }
        } else if (!(g_pPlayerState->powerups & 2)) {
            RemoveFromTickList(g_pGameState, p->bird);
            RemoveFromRenderList(g_pGameState, p->bird->ctx);
            delete p->bird;
            p->bird = 0;
        }
    }
    /* Grow or shrink towards the size the level asks for. */
    if (!p->dying) {
        if (p->tiny) {
            if (p->baseScaleX > 0x4000) p->SetSize(p->baseScaleX - 0x1000);
        } else if (g_pPlayerState->small) {
            if (p->baseScaleX > 0x8000) p->SetSize(p->baseScaleX - 0x1000);
        } else if (g_pGameState->worldScale == 0x10000) {
            if (p->baseScaleX < 0x10000) p->SetSize(p->baseScaleX + 0x1000);
        }
    }
    /* Flash while invulnerable; stay green without a body. */
    if (p->tintHold) p->tintHold--;
    else if (p->invuln) {
        s16 r, g, b;
        s16 pulse = ((g_pGameState->frame & 3) << 5) - 0x30;
        if (p->phartHeadTimer) {
            p->ctx->ghost = 1;
            r = pulse + 0x20;
            g = pulse + 0x60;
            b = pulse + 0x30;
        } else {
            p->ctx->ghost = 0;
            r = p->savedR + pulse;
            g = p->savedG + pulse;
            b = p->savedB + pulse;
        }
        if (r > 0xFF) r = 0xFF; else if (r < 0) r = 0;
        if (g > 0xFF) g = 0xFF; else if (g < 0) g = 0;
        if (b > 0xFF) b = 0xFF; else if (b < 0) b = 0;
        p->SetTint(r, g, b);
    } else if (p->phartHeadTimer) {
        p->ctx->ghost = 1;
        p->SetTint(0x20, 0x60, 0x30);
    } else {
        p->ctx->ghost = 0;
        p->SetTint(p->savedR, p->savedG, p->savedB);
    }
    if (p->afterimages && !(g_pGameState->frame & 7)) {
        Afterimage *copy = new Afterimage(p);
        AddToZOrderList(g_pGameState, copy);
        AddToXPositionList(g_pGameState, copy->ctx);
    }
}
