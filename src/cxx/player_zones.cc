/*
 * The zones painted over a level: conveyor and wind strips, rooms that move the
 * camera or change the music, the level doors, and places that colour the player.
 *
 * @const PlayerStateInit_CrouchSlide D_800A5D88
 * @switch PlayerProcessTileCollision jtbl_800118F4
 */
#include "game.hh"
#include "asset_names.hh"

extern "C" {
void SetSpawnOffsetGroup1(GameState *gs, s32 n);
void SetSpawnOffsetGroup2(GameState *gs, s32 n);
void SetGameMode(u8 mode);
s32 PlaySoundEffect(u32 id, s32 pan, s32 flag);
}
struct PlayerZones : Player {
    void DeathStart() asm("PlayerState_DeathStart");
    void Run() asm("PlayerStateInit_Run");
    void RunFast() asm("PlayerStateInit_RunFast");
    void CrouchSlide() asm("PlayerStateInit_CrouchSlide");
    bool IsDying() { return state == (TickFn)&PlayerZones::DeathStart; }
    bool IsRunning() {
        return (TickFn)&PlayerZones::Run == state || (TickFn)&PlayerZones::RunFast == state;
    }
};

static inline void SetStage(u8 v) { g_pGameState->nextLevel = v; }
extern "C" void PlayerProcessTileCollision(PlayerZones *p) {
    if (p->IsDying()) return;
    u32 zone;
    s32 value;
    if (!CheckTriggerZoneCollision(g_pGameState, p->WorldX(), p->WorldY(), &zone, &value)) return;
    switch (zone) {
    case 0:
        SetStage(value);
        break;
    case 42:
        if (p->IsRunning()) EntitySetState(p, (TickFn)&PlayerZones::CrouchSlide);
        break;
    case 61: p->push = -1; break;
    case 62: p->push = 1; break;
    case 63:
        p->push = -2;
        if (p->drifting) p->driftY = -1;
        break;
    case 64:
        p->push = 2;
        if (p->drifting) p->driftY = -1;
        break;
    case 65: p->driftY = -4; break;
    case 81:
        SetSpawnOffsetGroup1(g_pGameState, 1);
        p->leadX = 1;
        break;
    case 101:
        SetSpawnOffsetGroup1(g_pGameState, 0);
        p->leadX = 0;
        break;
    case 121:
        SetSpawnOffsetGroup1(g_pGameState, 2);
        p->leadX = 2;
        break;
    case 82:
        SetSpawnOffsetGroup2(g_pGameState, 1);
        p->leadY = 1;
        break;
    case 102:
        SetSpawnOffsetGroup2(g_pGameState, 0);
        p->leadY = 0;
        break;
    case 122:
        SetSpawnOffsetGroup2(g_pGameState, 2);
        p->leadY = 2;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7: {
        u8 mode = zone - 2;
        if (mode == p->gameMode) break;
        SetGameMode(mode);
        p->gameMode = mode;
        if (p->soundHandle >= 0 && p->state == (TickFn)&PlayerZones::RunFast && p->spriteId == SPR_KLAY_RUN_FAST) {
            s32 voice = PlaySoundEffect(FX_KLAY_RUN_FAST, 0xA0, 0);
            StopSPUVoice(p->soundHandle);
            p->soundHandle = voice;
        }
        break;
    }
    default:
        if (zone - 50 < 10) {
            u8 world = zone - 50;
            if (!g_pPlayerState->worlds[world]) {
                g_pPlayerState->worlds[world] = 1;
                PlayEntityPositionSound(p, FX_PICKUP_SECRET_AREA);
            }
        } else if (!p->keepTint) {
            HandleGenericTriggerZone(g_pGameState, zone, &p->savedR, &p->savedG, &p->savedB);
        }
        break;
    }
}
