#include "common.h"

/* Constructor and destructor of the table of preloaded sprites. */
INCLUDE_ASM("build/cxx", ClearAllLayerRenderSlots); /* src/cxx/layer.cc */

INCLUDE_ASM("build/cxx", DestroyLayerRendererObject); /* src/cxx/layer.cc */

/* Decodes every frame of a sprite into video memory. Class SlotTable in
 * src/cxx/layer.cc. */
INCLUDE_ASM("build/cxx", LoadSpriteFramesToVRAM); /* src/cxx/layer.cc */

INCLUDE_ASM("build/cxx", LoadSpriteHashArrayToVRAM); /* src/cxx/layer.cc */

INCLUDE_ASM("build/cxx", FreeLayerRenderSlot); /* src/cxx/layer.cc */

INCLUDE_ASM("build/cxx", FreeLayerSlotByEntityPointer); /* src/cxx/layer.cc */

INCLUDE_ASM("build/cxx", FreeLayerSlotsByEntityList); /* src/cxx/layer.cc */

INCLUDE_ASM("build/cxx", FreeAllLayerRenderSlots); /* src/cxx/layer.cc */

INCLUDE_ASM("build/cxx", SlotTable_FindSlot); /* src/cxx/layer.cc */

INCLUDE_ASM("build/cxx", ZeroEntityField); /* src/cxx/layer.cc */

/* Constructor of a reference to a preloaded sprite, by sprite id. */
INCLUDE_ASM("build/cxx", FindLayerSlotByEntityPointer); /* src/cxx/layer.cc */

INCLUDE_ASM("build/cxx", FindOrderingTableSlotById); /* src/cxx/layer.cc */

INCLUDE_ASM("build/cxx", SpriteSlotRefIsSet); /* src/cxx/layer.cc */

INCLUDE_ASM("build/cxx", SpriteSlotRefGetSize); /* src/cxx/layer.cc */

/* Returns the total animation frame count of the SpriteContext referenced by
 * the given slot (the slot's first member is a SpriteContext pointer). */
INCLUDE_ASM("build/cxx", GetSpriteFrameCount); /* src/cxx/layer.cc */

/* Resolve the pointer to a static sprite frame's metadata record: index the
 * slot's frame table (secondary_ptr) by frameIndex (0x14-byte entries) and
 * return that entry's first word. */
INCLUDE_ASM("build/cxx", GetSpriteFrameDataByIndex); /* src/cxx/layer.cc */

/* Copy a static sprite frame's texture parameters into the render primitive:
 * tpage (preserving the primitive's semi-transparency bits 5-6), U/V texture
 * coords, the CLUT id from the sprite asset +0x12, and the dirty flag. */
INCLUDE_ASM("build/cxx", SetupSpriteFromFrame); /* src/cxx/layer.cc */

/* These two: what gcc made for the static SlotTable in layer.cc. */
INCLUDE_ASM("build/cxx", FreeAllLayerRenderSlotsWrapper); /* src/cxx/layer.cc */

/* CRT-init variant: unconditionally zero word 0 of all 20 layer-render slots
 * (base @ D_8009AE58). Stores offset 0 directly (NOT ->entity at +4). */
INCLUDE_ASM("build/cxx", ClearAllLayerRenderSlots_CrtInit); /* src/cxx/layer.cc */

/* Zero-initialise the 0x1C-byte MenuEntityBase header and install the
 * "destroyed" placeholder vtable; callers overwrite the vtable once the
 * entity is fully built. Returns the entity (callers ignore it). `slot` is
 * an unreferenced frame pad (0x10). */
INCLUDE_ASM("build/cxx", InitMenuEntityWithVtable); /* src/cxx/entity_core.cc */

INCLUDE_ASM("build/cxx", InitMenuSpriteRenderContext); /* src/cxx/layer.cc */

INCLUDE_ASM("build/cxx", MenuEntityDestroyCallback); /* src/cxx/layer.cc */

INCLUDE_ASM("build/cxx", CLUTPaletteCycleTickCallback); /* src/cxx/layer.cc */

INCLUDE_ASM("build/cxx", CLUTColorLerpTickCallback); /* src/cxx/layer.cc */

/* PSY-Q RECT (libgpu): 8-byte rectangle for VRAM transfers (same local
 * definition pattern as effects.c). */

/* Upload a sprite render context's data to VRAM: type 0 (+0x34) is a texture
 * (16x1 LoadImage at the context's VRAM coords +0x28/+0x2A), type 1 a CLUT. */
INCLUDE_ASM("build/cxx", UploadTextureOrClut); /* src/cxx/layer.cc */

INCLUDE_ASM("build/cxx", CopyTextureData); /* src/cxx/layer.cc */

/* Install the palette-animation cycle callback + params on a sprite render
 * context (only if it has a CLUT backup buffer at +0x1C). */
INCLUDE_ASM("build/cxx", SetTexturePageParams); /* src/cxx/layer.cc */

INCLUDE_ASM("build/cxx", InitCLUTColorLerpEffect); /* src/cxx/layer.cc */

