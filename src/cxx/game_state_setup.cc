/*
 * Setting up the game state and reading the directory of the BLB file.
 */
#include "game.hh"
#include "screen.hh"
extern "C" GameState *g_pGameState = 0;
extern u32 magicCopy asm("D_801FC400");
extern "C" void InitSPUDefaults();
extern "C" u8 CdBLB_ReadSectors(u16 sector, u16 count, void *to);
extern "C" u8 BLB_ReadSectorsWrapper(u16 sector, u16 count, void *to);
extern "C" void InitLevelDataContext(LevelData *level, void *header, u8 (*read)(u32, u32));
extern "C" void SetSpriteTables(void *a, LevelData *level);
void GameState::LoadHeader() {
    InitSPUDefaults();
    g_pGameState = this;
    paletteCount = 0;
    newBackground = 0;
    worldScale = 0x10000;
    defs = 0;
    tileCount = 0;
    tiles = 0;
    palettes = 0;
    look.x = 0;
    look.y = 0;
    magic = 0x1234567;
    magicCopy = 0x1234567;
    header = SCREEN->work;
    buffer = header + 0x1000;
    CdBLB_ReadSectors(0, 2, header);
    level.Init((Header *)header, BLB_ReadSectorsWrapper);
    SetSpriteTables(0, &level);
}
