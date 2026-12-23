/*
 * Setting up the game state and reading the directory of the BLB file.
 */
#include "game.hh"
#include "screen.hh"
extern "C" {
GameState *g_pGameState = 0;
extern u32 magicCopy asm("D_801FC400");
void InitSPUDefaults();
u8 CdBLB_ReadSectors(u16 sector, u16 count, void *to);
u8 BLB_ReadSectorsWrapper(u16 sector, u16 count, void *to);
void InitLevelDataContext(LevelData *level, void *header, u8 (*read)(u32, u32));
void SetSpriteTables(void *a, LevelData *level);
void LoadBLBHeader(GameState *gs) {
    InitSPUDefaults();
    g_pGameState = gs;
    gs->paletteCount = 0;
    gs->newBackground = 0;
    gs->worldScale = 0x10000;
    gs->defs = 0;
    gs->tileCount = 0;
    gs->tiles = 0;
    gs->palettes = 0;
    gs->look.x = 0;
    gs->look.y = 0;
    gs->magic = 0x1234567;
    magicCopy = 0x1234567;
    gs->header = SCREEN->work;
    gs->buffer = gs->header + 0x1000;
    CdBLB_ReadSectors(0, 2, gs->header);
    gs->level.Init((Header *)gs->header, BLB_ReadSectorsWrapper);
    SetSpriteTables(0, &gs->level);
}
}
