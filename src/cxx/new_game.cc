/*
 * Starting the game: reads the level list and sets up everything about play.
 */
#include "game.hh"
extern "C" {
extern u8 D_8009D5F8[];
void RemapEntityTypesForLevel(GameState *gs);
void StartCDAudioForLevel(u8 level, u8 stage);
}
void GameState::Start(Pad *p) {
    g_pGameState->LoadHeader();
    LoadLevel(99);
    u8 world = g_pGameState->level.Level();
    if (world) {
        g_pPlayerState->p00[0] = world;
        g_pPlayerState->p00[1] = level.Stage();
    } else {
        g_pPlayerState->p00[0] = 1;
        g_pPlayerState->p00[1] = 1;
    }
    for (s16 i = 0; i < 8; i++) keys[i] = 0;
    keyPos = 0;
    frameStep = 0;
    frozen = 0;
    bossPlayer = 0;
    addPlayer = 0;
    resumed = 0;
    resumeMode = 0;
    SetResumeTint(0x40, 0x40, 0x40);
    polygons = 0;
    pad = p;
    resumeSmall = 0;
    savedDefs = 0;
    savedTicking = 0;
    playerDead = 0;
    deathShown = 0;
    levelOver = 0;
    quit = 0;
    nextLevel = 0;
    freezeWorld = 0;
    worldFrozen = 0;
    paused = 0;
    unpauseAtZero = 0;
    demo = 0;
    bonusLevel = 0;
    bonusTarget = 0;
    pauseTimer = 0;
    SetTick((TickFn)&GameState::Tick);
    RemapEntityTypesForLevel(this);
    paths = level.Paths();
    pathCount = level.PathCount();
    ForgetShownPaths();
    makers = (MakeFn *)D_8009D5F8;
    makerCount = 121;
    StartCDAudioForLevel(level.Level(), level.Stage());
    menuStage = 0;
    for (u8 i = 0; i < level.LevelCount(); i++) {
        if (menuStage < 10 && level.LevelHasPassword(i)) {
            u8 n = level.LevelNumber(i);
            if (n) {
                password[menuStage] = n;
                menuStage++;
            }
        }
    }
    g_pPlayerState->secrets = level.Secrets();
    MakePlayer();
}
