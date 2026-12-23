/*
 * Starting a level, and starting it again after a death.
 *
 * @symbol __9GameState   InitEntityWithTableAndSprite
 * @symbol __5World       InitEntityWithTable
 * @symbol _vt.9GameState  D_80012100
 * @symbol _vt.5World      D_80012100
 */
#include "game.hh"
#include "screen.hh"

GameState::GameState() { }
extern u8 *textures asm("D_800A595C");
extern "C" void StopAllSPUVoices();
extern "C" void FntLoad(s32 x, s32 y);
extern "C" s32 FntOpen(s32 x, s32 y, s32 w, s32 h, s32 clear, s32 size);
extern "C" void SetDumpFnt(s32 stream);
extern "C" void FreeAllLayerRenderSlots(u8 *t);
extern "C" void CleanupDeadEntities(GameState *w);
extern "C" void DecrementPlayerLives(PlayerState *s);
extern "C" void AddPreInitEntitiesToList(GameState *w);

void GameState::Respawn() {
    StopAllSPUVoices();
    ClearOrderingTables(g_pBlbHeapBase);
    DrawSync(0);
    SCREEN->SetBackground(0, 0, 0);
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
    WaitForVBlankIfNeeded(g_pBlbHeapBase);
    newBackground = 1;
    FntLoad(0x3C0, 0x100);
    SetDumpFnt(FntOpen(16, 32, 288, 200, 0, 512));
    if (worldFrozen) {
        Unfreeze();
        freezeWorld = 0;
    }
    if (savedDefs) {
        defs = savedDefs;
        savedDefs = 0;
    }
    g_pPlayerState->small = resumeSmall;
    levelOver = 0;
    quit = 0;
    playerDead = 0;
    deathShown = 0;
    nextLevel = 0;
    lead.x = 0;
    lead.y = 0;
    bouncing = 0;
    frame = 0;
    FreeLists();
    FreeAllLayerRenderSlots(textures);
    CleanupDeadEntities(this);
    ForgetShownPaths();
    DecrementPlayerLives(g_pPlayerState);
    LoadBackColour();
    AddPreInitEntitiesToList(this);
    MakeMovingTiles();
    MakeLayers();
    MakePlayer();
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
}
void GameState::StartOver(u8 next) {
    if (next) level.SeekLast();
    else level.SeekLevel(0, 1, 0);
    if (!StartLevel(99)) initPlayerState(g_pPlayerState);
}
