/* =============================================================================
 * InitGridSpriteContext.c  --  PC-port grid-line sprite context allocator
 * =============================================================================
 * Builds the oversized (0x108-byte) sprite context used by the grid-line /
 * grid-distortion effect. The tilemap layer named by the entity's spawn record
 * (+0x78, field +0xC) supplies the source bitmap; +0x0/+0x2 of that layer are
 * the grid's vertex counts, so the mesh has (cols-1)*(rows-1) cells and two
 * 0x28-byte-per-cell working buffers get allocated at +0xFC and +0x100.
 *
 * The context uses the grid vtable D_80010A30 rather than the plain sprite one
 * PrepareSpriteVRAMSlotForContext installs, and a brighter 0x80 tint.
 *
 * Transcribed from asm/nonmatchings/effects/InitGridSpriteContext.s
 * (0x800360B8). Called only by InitGridLineEntity; leaving it stubbed there
 * meant a NULL spriteContext and a segfault on levels 4 / 8 / 17.
 * ========================================================================== */
#include "common.h"
#include "globals.h"
#include "Game/entity.h"

extern u8 *AllocateFromHeap(void *heap, u32 size, u32 count, u8 flag);
extern void GetEntitySpawnData(u8 *base, u32 layerIndex, u8 **outPtr, u16 *outWidth);
extern u8 *PrepareSpriteVRAMSlotForContext(void *ctx, s16 zOrder, s16 width, s16 height, u8 mode);

extern u8 VT_GRID_SPRITE[] asm("D_80010A30");

void InitGridSpriteContext(Entity *e, s16 zOrder) {
    u8 *layer;
    u16 layerWidth;
    u8 *c;
    u8 cols, rows;

    GetEntitySpawnData((u8 *)g_pGameState, *(u16 *)((u8 *)e->pFrameTable + 0xC),
                       &layer, &layerWidth);

    c = AllocateFromHeap(g_pBlbHeapBase, 0x108, 1, 0);
    PrepareSpriteVRAMSlotForContext(c, zOrder,
                                    (s16)((*(u16 *)(layer + 4) + 3) & 0xFFFC),
                                    *(s16 *)(layer + 6), 2);

    *(u8 **)(c + 0x3C) = layer;
    *(void **)(c + 0x0C) = VT_GRID_SPRITE;
    *(s16 *)(c + 0x40) = (s16)layerWidth;
    c[0x34] = 0x80;
    c[0x35] = 0x80;
    c[0x36] = 0x80;

    cols = (u8)(*(u8 *)(*(u8 **)(c + 0x3C) + 0) - 1);
    c[0x104] = cols;
    rows = (u8)(*(u8 *)(*(u8 **)(c + 0x3C) + 2) - 1);
    c[0x105] = rows;
    c[0x106] = (u8)(c[0x104] * rows);

    *(u8 **)(c + 0xFC)  = AllocateFromHeap(g_pBlbHeapBase, 0x28, c[0x106], 0);
    *(u8 **)(c + 0x100) = AllocateFromHeap(g_pBlbHeapBase, 0x28, c[0x106], 0);

    e->spriteContext = c;
}
