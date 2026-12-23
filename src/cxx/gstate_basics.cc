/*
 * Starting a level, and starting it again after a death.
 *
 * @symbol __4Game    InitEntityWithTableAndSprite
 * @symbol __5Lists   InitEntityWithTable
 * @symbol _vt.4Game  D_80012100
 * @symbol _vt.5Lists D_80012100
 */
#include "world.hh"

struct Game : Lists { Game(); ~Game(); void Place(); };
Game::Game() { }
extern "C" {
extern u8 *textures asm("D_800A595C");
void StopAllSPUVoices();
void ClearOrderingTables(void *heap);
void DrawSync(s32 mode);
void FlushDebugFontAndEndFrame(void *heap);
void WaitForVBlankIfNeeded(void *heap);
void FntLoad(s32 x, s32 y);
s32 FntOpen(s32 x, s32 y, s32 w, s32 h, s32 clear, s32 size);
void SetDumpFnt(s32 stream);
void RestoreCheckpointEntities(Lists *w);
void FreeAllLayerRenderSlots(u8 *t);
void CleanupDeadEntities(Lists *w);
void ClearAlternateEntitySpawnFlags(Lists *w);
void DecrementPlayerLives(PlayerState *s);
void LoadBGColorFromTileHeader(Lists *w);
void AddPreInitEntitiesToList(Lists *w);
void InitAnimatedTileEntities(Lists *w);
void InitLayersAndTileState(Lists *w);
void SpawnPlayerAndEntities(Lists *w);
void AdvanceLevelSequence(LevelData *l);
void SeekToLevelInSequence(LevelData *l, s32 level, s32 stage, s32 mode);
u8 SetupAndStartLevel(Lists *w, s32 stage);
void initPlayerState(PlayerState *s);

void RespawnAfterDeath(Lists *w) {
    StopAllSPUVoices();
    ClearOrderingTables(g_pBlbHeapBase);
    DrawSync(0);
    Heap *heap = HEAP;
    heap->r0 = 0;
    heap->g0 = 0;
    heap->b0 = 0;
    heap->r1 = 0;
    heap->g1 = 0;
    heap->b1 = 0;
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
    WaitForVBlankIfNeeded(g_pBlbHeapBase);
    w->newBackground = 1;
    FntLoad(0x3C0, 0x100);
    SetDumpFnt(FntOpen(16, 32, 288, 200, 0, 512));
    if (w->worldFrozen) {
        RestoreCheckpointEntities(w);
        w->freezeWorld = 0;
    }
    if (w->keptSpawns) {
        w->spawns = w->keptSpawns;
        w->keptSpawns = 0;
    }
    g_pPlayerState->small = w->resumeSmall;
    w->levelOver = 0;
    w->quit = 0;
    w->playerDead = 0;
    w->deathShown = 0;
    w->nextLevel = 0;
    w->lead.x = 0;
    w->lead.y = 0;
    w->bouncing = 0;
    w->frame = 0;
    w->FreeLists();
    FreeAllLayerRenderSlots(textures);
    CleanupDeadEntities(w);
    ClearAlternateEntitySpawnFlags(w);
    DecrementPlayerLives(g_pPlayerState);
    LoadBGColorFromTileHeader(w);
    AddPreInitEntitiesToList(w);
    InitAnimatedTileEntities(w);
    InitLayersAndTileState(w);
    SpawnPlayerAndEntities(w);
    FlushDebugFontAndEndFrame(g_pBlbHeapBase);
}
void StartLevelWithResetOrAdvance(Lists *w, u8 next) {
    if (next) AdvanceLevelSequence(&w->level);
    else SeekToLevelInSequence(&w->level, 0, 1, 0);
    if (!SetupAndStartLevel(w, 99)) initPlayerState(g_pPlayerState);
}
}
