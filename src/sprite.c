#include "common.h"

INCLUDE_ASM("build/cxx", InitBasicEntityWithVtable); /* src/cxx/sprite_basics.cc */

INCLUDE_ASM("build/cxx", PrepareSpriteVRAMSlotForContext); /* src/cxx/sprite.cc */

/* InitSpriteContextDefaults @ 0x80015614 — zero-init a sprite render context +
 * install default vtable (+0xC), 1.0 scale (0x10000 @ +0x1C/+0x20), white tint
 * (+0x34..0x36=0x40); id@+0x8, +0xA/+0x33=1. */
INCLUDE_ASM("build/cxx", InitSpriteContextDefaults); /* src/cxx/sprite.cc */

INCLUDE_ASM("build/cxx", FreeTextureResource); /* src/cxx/sprite.cc */

INCLUDE_ASM("build/cxx", RenderSpriteOrScaledQuad); /* src/cxx/sprite.cc */

/* PSY-Q RECT (libgpu): 8-byte rectangle for VRAM transfers (same local
 * definition pattern as layer.c / effects.c). */

/* Upload the sprite context's decoded pixel buffer into its reserved VRAM
 * slot (+0x10/+0x12), if one was reserved (+0x2E). The transfer width is in
 * 16-bit VRAM words: mode (+0x32) 0 = 4-bit ((w+1)>>2), 1 = 8-bit
 * ((w+1)>>1), else 16-bit direct, then rounded up to even. */
INCLUDE_ASM("build/cxx", UploadTextureToVRAM); /* src/cxx/sprite_basics.cc */

/* Upload the sprite context's palette into its CLUT slot (+0x18/+0x1A),
 * skipped when no CLUT id (+0x26) or in 16-bit direct colour (+0x32 == 2).
 * With the stp flag (+0x38) set, the palette is first copied into a heap
 * temp with the STP bit forced on every entry except index 0, so the
 * sprite participates in semi-transparency; the temp is freed after a
 * DrawSync. 4-bit palettes upload as a 16x1 LoadImage, 8-bit via LoadClut. */
INCLUDE_ASM("build/cxx", UploadCLUTToVRAM); /* src/cxx/sprite_basics.cc */

INCLUDE_ASM("build/cxx", InitTilemapLayerRendering); /* src/cxx/tile_grids.cc */

INCLUDE_ASM("build/cxx", FreeMultiAllocResource); /* src/cxx/tile_grids.cc */

INCLUDE_ASM("build/cxx", RenderTilemapLayerWithScroll); /* src/cxx/sprite_basics.cc */

INCLUDE_ASM("build/cxx", RenderTilemapHorizontalScroll); /* src/cxx/tile_grids.cc */

INCLUDE_ASM("build/cxx", RenderTilemapVerticalScroll); /* src/cxx/tile_grids.cc */

INCLUDE_ASM("build/cxx", SetupTilemapPrimitives); /* src/cxx/tile_grids.cc */

INCLUDE_ASM("build/cxx", RenderTilemapSprites16x16); /* src/cxx/tile_grids.cc */

INCLUDE_ASM("build/cxx", InitTilemapLayer16x16); /* src/cxx/tile_grids.cc */

INCLUDE_ASM("build/cxx", FreeResourceType2); /* src/cxx/tile_grids.cc */

INCLUDE_ASM("build/cxx", RenderTilemapPrimitivesWithBounds); /* src/cxx/tile_grids.cc */

INCLUDE_ASM("build/cxx", InitTileLayerPrimitives); /* src/cxx/tile_grids.cc */

INCLUDE_ASM("build/cxx", FreeResourceType3); /* src/cxx/tile_grids.cc */

INCLUDE_ASM("build/cxx", RenderTilemapWithWrapAround); /* src/cxx/tile_grids.cc */

