/*
 * Setting up the game state and reading the directory of the BLB file.
 */
#include "game.hh"
struct Screen { s16 w, h; u8 p04[0xA64C]; u8 *work; };
extern "C" {
GameState *g_pGameState = 0;
extern u32 magicCopy asm("D_801FC400");
void InitSPUDefaults();
u8 CdBLB_ReadSectors(u16 sector, u16 count, void *to);
u8 BLB_ReadSectorsWrapper(u32 sector, u32 count);
void InitLevelDataContext(u8 *level, void *header, u8 (*read)(u32, u32));
void SetSpriteTables(void *a, u8 *level);
struct StateTail { u8 p00[0x12C]; u32 magic; u8 p130; };
void LoadBLBHeader(GameState *gs) {
    InitSPUDefaults();
    g_pGameState = gs;
    gs->paletteGroupCount = 0;
    ((StateTail *)gs)->p130 = 0;
    gs->worldScale = 0x10000;
    gs->defs = 0;
    gs->tileCount = 0;
    gs->tiles = 0;
    gs->paletteGroups = 0;
    gs->look.x = 0;
    gs->look.y = 0;
    ((StateTail *)gs)->magic = 0x1234567;
    magicCopy = 0x1234567;
    *(u8 **)gs->p40 = ((Screen *)g_pBlbHeapBase)->work;
    gs->buffer = *(u8 **)gs->p40 + 0x1000;
    CdBLB_ReadSectors(0, 2, *(u8 **)gs->p40);
    InitLevelDataContext(gs->level, *(u8 **)gs->p40, BLB_ReadSectorsWrapper);
    SetSpriteTables(0, gs->level);
}
}
