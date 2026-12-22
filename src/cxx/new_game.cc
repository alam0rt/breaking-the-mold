/*
 * Starting the game: reads the level list and sets up everything about play.
 */
#include "game.hh"
extern "C" {
extern u8 D_8009D5F8[];
void LoadBLBHeader(GameState *gs);
void InitializeAndLoadLevel(GameState *gs, u8 level);
u8 GetCurrentLevelAssetIndex(u8 *level);
void RemapEntityTypesForLevel(GameState *gs);
void *GetVehicleDataPtr(u8 *level);
u16 GetTileHeaderField16(u8 *level);
void ClearAlternateEntitySpawnFlags(GameState *gs);
void StartCDAudioForLevel(u8 level, u8 stage);
u8 GetLevelCount(u8 *level);
u8 GetLevelFlagByIndex(u8 *level, u8 i);
u8 GetLevelAssetIndex(u8 *level, u8 i);
u8 GetTileHeaderWorldIndex(u8 *level);
void SpawnPlayerAndEntities(GameState *gs);
}
struct FrameTick : EntityBase { void Frame() asm("GameModeCallback"); };
struct Game : GameState {
    void SetTick(TickFn f) { tick = f; }
    void Start(Pad *p) asm("InitGameState");
};
void Game::Start(Pad *p) {
    LoadBLBHeader(g_pGameState);
    InitializeAndLoadLevel(this, 99);
    u8 world = GetCurrentLevelAssetIndex(g_pGameState->level);
    if (world) {
        g_pPlayerState->p00[0] = world;
        g_pPlayerState->p00[1] = GetCurrentStageIndex(level);
    } else {
        g_pPlayerState->p00[0] = 1;
        g_pPlayerState->p00[1] = 1;
    }
    for (s16 i = 0; i < 8; i++) keys[i] = 0;
    keyPos = 0;
    frameStep = 0;
    frozen = 0;
    bossPlayer = 0;
    f18D = 0;
    resumed = 0;
    resumeMode = 0;
    SetResumeTint(0x40, 0x40, 0x40);
    pool = 0;
    pad = p;
    f14B = 0;
    savedDefs = 0;
    f134 = 0;
    f144 = 0;
    f145 = 0;
    f146 = 0;
    f147 = 0;
    f148 = 0;
    f149 = 0;
    f14A = 0;
    paused = 0;
    unpauseAtZero = 0;
    demo = 0;
    bonusLevel = 0;
    bonusTarget = 0;
    pauseTimer = 0;
    SetTick((TickFn)&FrameTick::Frame);
    RemapEntityTypesForLevel(this);
    vehicleData = GetVehicleDataPtr(level);
    f168 = GetTileHeaderField16(level);
    ClearAlternateEntitySpawnFlags(this);
    makers = D_8009D5F8;
    makerCount = 121;
    StartCDAudioForLevel(GetCurrentLevelAssetIndex(level), GetCurrentStageIndex(level));
    menuStage = 0;
    for (u8 i = 0; i < GetLevelCount(level); i++) {
        if (menuStage < 10 && GetLevelFlagByIndex(level, i)) {
            u8 n = GetLevelAssetIndex(level, i);
            if (n) {
                password[menuStage] = n;
                menuStage++;
            }
        }
    }
    g_pPlayerState->p04 = GetTileHeaderWorldIndex(level);
    SpawnPlayerAndEntities(this);
}
