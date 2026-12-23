/*
 * The zones painted over a level: conveyor and wind strips, rooms that move the
 * camera or change the music, the level doors, and places that colour the player.
 *
 * @const PlayerStateInit_CrouchSlide D_800A5D88
 * @switch PlayerProcessTileCollision jtbl_800118F4
 */
#include "player.hh"
#include "asset_names.hh"
#include "player_states.hh"

extern "C" {
void SetGameMode(u8 mode);
}

static inline void SetStage(u8 v) { g_pGameState->nextLevel = v; }
void Player::CheckTiles() {
    if (IsDying()) return;
    u32 zone;
    s32 value;
    if (!g_pGameState->FindZone(WorldX(), WorldY(), &zone, &value)) return;
    switch (zone) {
    case 0:
        SetStage(value);
        break;
    case 42:
        if (IsRunning()) SetState((TickFn)&Player::CrouchSlide);
        break;
    case 61: push = -1; break;
    case 62: push = 1; break;
    case 63:
        push = -2;
        if (drifting) driftY = -1;
        break;
    case 64:
        push = 2;
        if (drifting) driftY = -1;
        break;
    case 65: driftY = -4; break;
    case 81:
        g_pGameState->SetLeadX(1);
        leadX = 1;
        break;
    case 101:
        g_pGameState->SetLeadX(0);
        leadX = 0;
        break;
    case 121:
        g_pGameState->SetLeadX(2);
        leadX = 2;
        break;
    case 82:
        g_pGameState->SetLeadY(1);
        leadY = 1;
        break;
    case 102:
        g_pGameState->SetLeadY(0);
        leadY = 0;
        break;
    case 122:
        g_pGameState->SetLeadY(2);
        leadY = 2;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7: {
        u8 mode = zone - 2;
        if (mode == gameMode) break;
        SetGameMode(mode);
        gameMode = mode;
        if (soundHandle >= 0 && state == (TickFn)&Player::RunFast && spriteId == SPR_KLAY_RUN_FAST) {
            s32 voice = PlaySoundEffect(FX_KLAY_RUN_FAST, 0xA0, 0);
            StopSPUVoice(soundHandle);
            soundHandle = voice;
        }
        break;
    }
    default:
        if (zone - 50 < 10) {
            u8 secret = zone - 50;
            if (!g_pPlayerState->secretSeen[secret]) {
                g_pPlayerState->secretSeen[secret] = 1;
                Play(FX_PICKUP_SECRET_AREA);
            }
        } else if (!keepTint) {
            g_pGameState->ZoneTint(zone, &savedR, &savedG, &savedB);
        }
        break;
    }
}
