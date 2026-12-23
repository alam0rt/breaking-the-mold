#include "common.h"

/* The destruct/notify slot of the entity vtable: a {this-adjustment, handler}
 * pair, the same shape as the {argOffset, tickFn} pair BlbEntityVtable names
 * at +0x10/+0x14. The handler is invoked as fn(entity + adjust, eventId). */

/* u32->u16 trampoline around CdBLB_ReadSectors. Installed by LoadBLBHeader
 * as the streaming-read callback in InitLevelDataContext so the asset
 * loader can call back into the CD layer with a stable signature. */
INCLUDE_ASM("build/cxx", BLB_ReadSectorsWrapper); /* src/cxx/blb_basics.cc */

/* Generic constructor for a BLB-heap-allocated entity: runs the standard
 * vtable init, patches the vtable ptr at +0x18 to g_EntityVtable_SimpleDestruct,
 * then pass-initialises the embedded sub-object at +0x84. */
INCLUDE_ASM("build/cxx", InitEntityWithTable); /* src/cxx/blb_basics.cc */

/* BLB bootstrap. Reads the first two sectors (0x1000-byte BLB header) into
 * the BLB heap, stashes the GameState ptr, writes the 0x01234567 sentinel
 * into GameState+0x12C, then hands off to InitLevelDataContext (with
 * BLB_ReadSectorsWrapper as the I/O callback) and SetSpriteTables. */
INCLUDE_ASM("build/cxx", LoadBLBHeader); /* src/cxx/game_state_setup.cc */

/* GameState teardown. Swaps the polymorphic vtable slot (+0x18) to
 * SimpleDestruct for cleanup, drops from update / Z-order / def lists, deletes
 * the previous spawn-list buffer at +0x3C and the embedded LevelDataContext at
 * +0x84, swaps the vtable to LevelDestroy, then (if flags&1) frees the scene
 * object itself back to the BLB heap. */
INCLUDE_ASM("build/cxx", DestroyEntity); /* src/cxx/blb_basics.cc */

/* Frees the scene's tile-render lookup table (ptr at +0x108, count at +0x104)
 * back to the BLB heap and zeroes the queue-busy latch at heap+0xA08A. Likely
 * should be FreeTileRenderState. */
INCLUDE_ASM("build/cxx", RemoveFromUpdateQueue); /* src/cxx/blb_basics.cc */

/* Walks this entity's per-instance Z-order array (count at +0x114, base at
 * +0x110), fires the child destruct vtable (type 3) on each, then frees the
 * array back to the BLB heap and clears the count. */
/* Tears down GameState's palette-group array at +0x110/+0x114: deletes each
 * live group through its virtual destructor (the 3 passed as a1 is gcc's hidden
 * "destroy and free" flag, not an event id), then frees and clears the array.
 */
INCLUDE_ASM("build/cxx", RemoveFromZOrderList); /* src/cxx/blb.cc */

/* Main per-frame entity tick driver (input is a GameState*). Walks the
 * update list at GameState+0x1C, dispatches each entity's tick vtable,
 * fires UpdateCameraPositionSmooth once at the player anchor (state >=
 * 0x7D0), runs DeferredEntityRemoval after each, bumps frame counter +0x10C. */
INCLUDE_ASM("build/cxx", EntityTickLoopWithCamera); /* src/cxx/level_lists.cc */

/* Single-entity removal path used inside the tick loop. If the kill-request
 * fields at +0x34/+0x38 are set, drops from update / render / tick lists,
 * fires the destruct vtable (type 3), then clears the request. */
/* Single-entity removal path used inside the tick loop. If the kill-request
 * fields at +0x34/+0x38 are set, drops from update / render / tick lists,
 * fires the destruct vtable (type 3), then clears the request. */
INCLUDE_ASM("build/cxx", DeferredEntityRemoval); /* src/cxx/blb.cc */

/* World::Flush runs the post-draw virtual on each entity and handles
 * pending removals. It does not destroy the entire list. */
INCLUDE_ASM("build/cxx", EntityRemoval); /* src/cxx/blb.cc */

/* Plain (no-camera) variant of the per-frame tick driver. Iterates the
 * GameState tick list at +0x1C, fetches the tick fn at vtable+0x14 and the
 * arg-offset at vtable+0x10, and invokes tick_fn(entity + offset). */
INCLUDE_ASM("build/cxx", EntityTickLoop); /* src/cxx/blb.cc */

/* Per-frame entity render pass. If the dirty flag at +0x130 is set, copies
 * the queued backdrop RGB at +0x131..+0x133 into both GPU draw-env buffers
 * on the BLB heap (offsets 0x1D and 0x505D -- the double-buffered DRAWENVs),
 * then walks the render list at +0x20 and calls each entity's render vtable. */
INCLUDE_ASM("build/cxx", RenderEntities); /* src/cxx/blb_basics.cc */

/* Default destruct vtable entry. When dispatched with type 3 (the "request
 * kill" code used by DeferredEntityRemoval / EntityRemoval /
 * RemoveFromZOrderList) it stashes arg3/arg2 into the entity's +0x34/+0x38
 * kill-request slots; for any other type it returns 0 with no effect. */
INCLUDE_ASM("build/cxx", EntityDestructCallback); /* src/cxx/blb_basics.cc */

/* Inserts `entity` into the GameState's z-sorted tick list (head at +0x1C),
 * keeping nodes ascending by Entity.allocSize (+0x10). Allocates an 8-byte EntityListNode
 * from the BLB heap for each insert. Empty-list and append-at-tail cases share
 * the node-init tail. */
INCLUDE_ASM("build/cxx", AddToZOrderList); /* src/cxx/blb_basics.cc */

/* Node of the z-sorted *render* list (GameState +0x20). Same 8-byte cell as
 * EntityListNode, but the payload is a sprite render context (BasicEntity),
 * sorted on its zOrder at +0x08 rather than on an Entity field. */

/* Inserts `item` into the GameState's render list (head at +0x20), keeping
 * nodes *descending* by BasicEntity.zOrder (+0x08) -- the mirror image of
 * AddToZOrderList's ascending order, so back-to-front draw order falls out of
 * a forward walk. Otherwise identical: 8-byte node from the BLB heap, and the
 * empty-list / append-at-tail cases share the node-init tail. */
INCLUDE_ASM("build/cxx", AddToXPositionList); /* src/cxx/blb_basics.cc */

/* Inserts `entity` into the GameState's collision/update queue (head at +0x24).
 * Byte-for-byte the AddToZOrderList body with a different list head. */
INCLUDE_ASM("build/cxx", AddToUpdateQueue); /* src/cxx/blb_basics.cc */

/* Word-aligned view of an EntityDefinition, used only for the block copy in
 * AddToEntityList. EntityDefinition is all u16, so it carries 2-byte alignment
 * and cc1 copies it with the unaligned lwl/lwr + swl/swr pairs; the ROM's copy
 * is six plain lw/sw, i.e. the original descriptor type was word-aligned. */

/* Node of the spawn-definition list (GameState +0x28). */

/* Takes a private BLB-heap copy of the caller's 24-byte spawn descriptor and
 * prepends it to the GameState's spawn-definition list (+0x28). Two heap
 * allocations per call: 0x18 for the copy, 8 for the list cell. */
INCLUDE_ASM("build/cxx", AddToEntityList); /* src/cxx/blb_basics.cc */

/* Singly-linked node prepended to an object's entity-definition list (head at
 * +0x28). Each node is an 8-byte cell allocated from the BLB heap. */

INCLUDE_ASM("build/cxx", AddToEntityDefList); /* src/cxx/blb_basics.cc */

/* Registers `entity` with both of the GameState's z-sorted lists in one go:
 * the AddToZOrderList body (tick list, +0x1C, ascending by +0x10) followed by
 * the AddToXPositionList body (render list, +0x20, descending by zOrder)
 * applied to the entity's sprite render context at +0x34. Both bodies are
 * emitted inline -- gcc 2.7.2 does not inline, so the ROM really does carry
 * the duplicated code. */
INCLUDE_ASM("build/cxx", AddEntityToSortedRenderList); /* src/cxx/blb_basics.cc */

/* Object the layer inserters are handed by InitLayersAndTileState. It is NOT
 * an Entity: it carries the MenuEntityBase-shaped header (tick-list sort key
 * at +0x10) but +0x1C holds a pointer to the layer's sprite render context,
 * where a real Entity has renderMarker. Fields beyond the two the inserters
 * touch are unidentified. */

/* Shared body of the "register with both z-sorted lists" entry points: the
 * AddToZOrderList body (tick list, +0x1C, ascending by the entry's +0x10 sort
 * key) followed by the AddToXPositionList body (render list, +0x20, descending
 * by BasicEntity.zOrder) applied to the entry's render context. Callers differ
 * only in where that render context hangs off the entry, which the entry type
 * carries as `renderItem`.
 *
 * The ROM emits this body verbatim at each site because gcc 2.7.2 does not
 * inline; sharing the source through a macro keeps the copies in lockstep,
 * since a macro is pure textual substitution and every expansion hands cc1 the
 * identical token stream -- the byte-match is guaranteed, not approximate. */

INCLUDE_ASM("build/cxx", AddLayerToRenderList_Standard); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", AddLayerToRenderList_Medium); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", AddLayerToRenderList_Small); /* src/cxx/blb_basics.cc */

/* Entry type accepted by AddEntityToBothLists. Same shape as LayerListEntry
 * but its render context hangs at +0x20 rather than +0x1C; like that one it is
 * not a plain Entity (a real Entity has renderCallback at +0x20). */

INCLUDE_ASM("build/cxx", AddEntityToBothLists); /* src/cxx/blb_basics.cc */

/* Unlink the first tick-list node (head at GameState+0x1C; node = {next,
 * entity}) whose entity matches, free the 8-byte node. Returns 1 on hit. */
INCLUDE_ASM("build/cxx", RemoveFromTickList); /* src/cxx/blb_basics.cc */

/* Same unlink on the render list (head at GameState+0x20). */
INCLUDE_ASM("build/cxx", RemoveFromRenderList); /* src/cxx/blb_basics.cc */

/* Void variant on the update queue (head at +0x24). */
INCLUDE_ASM("build/cxx", RemoveEntityFromUpdateQueue); /* src/cxx/blb_basics.cc */

/* Inverse of BLB_ADD_TO_SORTED_LISTS: walk a list, unlink the first node whose
 * payload is `targetExpr`, and give the 8-byte cell back to the BLB heap. Like
 * the insert bodies this is emitted verbatim at every site, so it is shared as
 * a macro rather than a helper cc1 would never inline. */

/* Re-sorts an already-registered render item to a new z-order: unlink its node,
 * write the new key, then re-run the AddToXPositionList insert. The insert half
 * is spelled out rather than shared with BLB_ADD_TO_SORTED_LISTS because its
 * sort key comes from the argument instead of the item. */
INCLUDE_ASM("build/cxx", ChangeRenderZOrder); /* src/cxx/blb_basics.cc */

/* Drops `child` from every list the GameState holds it in -- the collision
 * queue (+0x24) and tick list (+0x1C) by identity, the render list (+0x20) by
 * its sprite render context -- then sends it the destruct notification (event
 * 3) through the {adjust, handler} vtable pair. */
INCLUDE_ASM("build/cxx", RemoveEntityFromAllLists); /* src/cxx/blb_basics.cc */

/* Drains the GameState's tick list (+0x1C), freeing each 8-byte node back to
 * the BLB heap. The payload entities are not touched -- they are owned by the
 * other lists. Same body as ClearEntityDefList's second half, including the
 * heap-temp-before-next ordering that sinks the list-head store into the jal
 * delay slot. */
INCLUDE_ASM("build/cxx", ClearTickList); /* src/cxx/blb_basics.cc */

/* ClearTickList for the render list (+0x20). */
INCLUDE_ASM("build/cxx", FreeEntityListA); /* src/cxx/blb_basics.cc */

/* ClearTickList for the collision/update queue (+0x24). */
INCLUDE_ASM("build/cxx", FreeEntityListB); /* src/cxx/blb_basics.cc */

/* Frees every node of the entity-def list at entity+0x28: each node's payload
 * (+0x4) first, then the 8-byte node itself, advancing the list head. */
INCLUDE_ASM("build/cxx", ClearEntityDefList); /* src/cxx/blb_basics.cc */

/* Tears down all three of a GameState's entity lists. The render (+0x20) and
 * collision (+0x24) lists just have their nodes freed -- they hold borrowed
 * references. The tick list (+0x1C) owns its entities, so each live one gets
 * a destruct notification (event 3) through its vtable before its node goes
 * back to the heap. The third loop is written as a goto loop on purpose: cc1
 * rotates while/for to a bottom test, but the ROM keeps the top test with an
 * unconditional jump back. */
INCLUDE_ASM("build/cxx", FreeEntityLists); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", CheckPointCollisionAndNotify); /* src/cxx/box_events.cc */

INCLUDE_ASM("build/cxx", DispatchEventToCollidingEntity); /* src/cxx/box_events.cc */

INCLUDE_ASM("build/cxx", BroadcastPointCollision); /* src/cxx/box_events.cc */

INCLUDE_ASM("build/cxx", BroadcastBoxCollision); /* src/cxx/box_events.cc */

INCLUDE_ASM("build/cxx", SendMessageToPlayer); /* src/cxx/level_lists.cc */

INCLUDE_ASM("build/cxx", SendMessageToPlayerVariant); /* src/cxx/level_lists.cc */

INCLUDE_ASM("build/cxx", TestPointAgainstEntities); /* src/cxx/level_lists.cc */

INCLUDE_ASM("build/cxx", CheckBoxCollision); /* src/cxx/box_events.cc */

INCLUDE_ASM("build/cxx", GetCameraSpeedSlow); /* src/cxx/camera.cc */

INCLUDE_ASM("build/cxx", GetCameraSpeedFalling); /* src/cxx/camera.cc */

INCLUDE_ASM("build/cxx", GetCameraSpeedMoving); /* src/cxx/camera.cc */

INCLUDE_ASM("build/cxx", UpdateCameraPositionSmooth); /* src/cxx/camera.cc */

INCLUDE_ASM("build/cxx", SetCameraPositionDirect); /* src/cxx/camera.cc */

/* Look up the collision-attribute byte for the tile containing world pixel
 * (px,py): convert to tile coords, offset by the map origin (+0x6C/+0x6E),
 * bounds-check against the map size (+0x70/+0x72), and index the attribute
 * grid at +0x68. Returns 0 when out of bounds or no grid is loaded. */
INCLUDE_ASM("build/cxx", GetTileAttributeAtPosition); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SpawnOnScreenEntities); /* src/cxx/spawn_near.cc */

INCLUDE_ASM("build/cxx", CleanupDeadEntities); /* src/cxx/level_lists.cc */

/* Screen-bounds cull test: returns 1 if the entity's world position
 * (+0x44/+0x46) is more than 16px outside the box (x1,y1,x2,y2 s16 quad),
 * using the screen w/h pair at *g_pBlbHeapBase for the far edges. */
INCLUDE_ASM("build/cxx", IsEntityOffScreen_EntityLoop); /* src/cxx/blb_basics.cc */

/* CheckTriggerZoneCollision @ 0x800245BC — point-in-rect scan of the entity's
 * trigger-zone array (base +0x74, count +0x78; 0x10-byte entries: s16
 * xMin,yMin,xMax,yMax + two s32 payloads), returns 1 + payloads on first hit.
 * Body derived, but the ROM keeps TWO induction pointers (base t0 and base+0xC
 * a1 with negative offsets) and hoists the count!=0 test into the loop head;
 * single-pointer C restructures the loop (different size, shifts downstream).
 * Permuter/two-IV territory — shelved. */
INCLUDE_ASM("build/cxx", CheckTriggerZoneCollision); /* src/cxx/level_lists.cc */

/* Marks the level background colour as valid (+0x130 = 1) and copies the RGB
 * triple from the level's tile header into the entity at +0x131..+0x133. */
INCLUDE_ASM("build/cxx", LoadBGColorFromTileHeader); /* src/cxx/blb_basics.cc */

/* Copies the level's secondary RGB triple from the tile header (via
 * GetSecondaryColorPtr) into the entity at +0x127..+0x129. Sibling of
 * LoadBGColorFromTileHeader, but with no "valid" flag byte. */
INCLUDE_ASM("build/cxx", LoadSecondaryColorFromTileHeader); /* src/cxx/blb_basics.cc */

/* Fetches the tile spawn coordinates for this level and converts them to
 * pixel-space entity spawn position: x = (tileX << 4) + 8 (tile centre),
 * y = (tileY << 4) + 15 (tile bottom). */
INCLUDE_ASM("build/cxx", InitPlayerSpawnPosition); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", InitLayersAndTileState); /* src/cxx/level_layers.cc */

INCLUDE_ASM("build/cxx", InitTileAttributeState); /* src/cxx/level_lists.cc */

INCLUDE_ASM("build/cxx", LoadEntitiesFromAsset501); /* src/cxx/level_lists.cc */

INCLUDE_ASM("build/cxx", InitAnimatedTileEntities); /* src/cxx/level_lists.cc */

INCLUDE_ASM("build/cxx", AddPreInitEntitiesToList); /* src/cxx/level_lists.cc */

INCLUDE_ASM("build/cxx", LoadTileDataToVRAM); /* src/cxx/tile_loading.cc */

/* Resolves the spawn tilemap layer: writes the layer's data pointer to *outPtr
 * and its width to *outWidth, reading from the level context embedded at +0x84. */
INCLUDE_ASM("build/cxx", GetEntitySpawnData); /* src/cxx/blb_basics.cc */

/* Copies the tilemap layer index for `layerIndex` from the level's tilemap
 * region (src + 0x84) into the destination entity, returning it. */
INCLUDE_ASM("build/cxx", SetEntitySpawnData); /* src/cxx/blb_basics.cc */

/* Maps a facing/direction code to the horizontal glide-spawn offset stored in
 * GameState.glide_boss_state_x: 0 -> centred, 1 -> left (-0x30), 2 -> right
 * (+0x30). Any other value leaves the field untouched. */
INCLUDE_ASM("build/cxx", SetSpawnOffsetGroup1); /* src/cxx/blb_basics.cc */

/* Vertical counterpart of SetSpawnOffsetGroup1: maps the direction code to
 * GameState.glide_boss_state_y (0 / -0x30 / +0x30). */
INCLUDE_ASM("build/cxx", SetSpawnOffsetGroup2); /* src/cxx/blb_basics.cc */

/* Thin GameState wrapper: resolves the asset index of the current level from
 * the LevelDataContext embedded at GameState+0x84. */
INCLUDE_ASM("build/cxx", GetLevelAssetIndexFromGameState); /* src/cxx/blb_basics.cc */

/* GameState wrapper: fetches the current level's display name string from the
 * embedded LevelDataContext. */
INCLUDE_ASM("build/cxx", GetLevelNameFromGameState); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GetStageIndexFromGameState); /* src/cxx/blb_basics.cc */

/* The rest of GameState's accessors. The original inlined them everywhere, so
 * these copies are never called; they do show each field's type and use. */

INCLUDE_ASM("build/cxx", GetGameStateLevelContext); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GetGameStateLayer1TintB); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GetGameStateLayer1TintG); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GetGameStateLayer1TintR); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GetGameStateLayer0TintB); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GetGameStateLayer0TintG); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GetGameStateLayer0TintR); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SetGameStateGlideBossFlag); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GetGameStateWorldScale); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SetGameStateWorldScale); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", StartScreenShakeFrom20); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", StartScreenShakeFrom29); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GetGameStateSpawnPoint); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SetGameStateSpawnPoint); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SetGameStateFrameCounter); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GetGameStateFrameCounter); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SetGameStateEntityTypeTable); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SetGameStateTileCollision); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SetGameStatePlayerHitbox); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SetGameStateCameraFollowDirection); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SetGameStateCameraModeFlags); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SetGameStateBounceActive); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GetGameStateSubject); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SetGameStateSubject); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SetGameStatePlayer); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GetGameStateCameraLimitY); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GetGameStateCameraLimitX); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SetGameStateCameraLimitY); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SetGameStateCameraLimitX); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GetGameStateCameraY); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GetGameStateCameraX); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SetGameStateCameraY); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", SetGameStateCameraX); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GetGameStateCollisionList); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GameStateEmpty1); /* src/cxx/blb_basics.cc */

INCLUDE_ASM("build/cxx", GameStateEmpty2); /* src/cxx/blb_basics.cc */

/* Forward decl: the size argument is currently ignored by the callee body. */

/* Level-teardown destructor: installs the level-destroy vtable at +0x18, then
 * (when the caller requests it via bit 0) frees the entity's storage. */
INCLUDE_ASM("build/cxx", EntityDestructor_Simple2); /* src/cxx/blb_basics.cc */

/* Returns an entity's backing storage to the BLB heap without running any
 * teardown/destructor logic first. `size` is accepted for call-site symmetry
 * but is not consulted by the free path. */
INCLUDE_ASM("build/cxx", FreeEntityNoTeardown_80025964); /* src/cxx/blb_basics.cc */

/* .data migration (Phase 4): pooled-blob island carved to this TU's .o(.data). */
u8 D_8009B038[60] asm("D_8009B038") = {
    0x00, 0x00, 0xFF, 0xFF, 0x00, 0x00, 0x01, 0x00,
    0x01, 0x00, 0xFF, 0xFF, 0xFE, 0xFF, 0x00, 0x00,
    0x02, 0x00, 0x02, 0x00, 0x01, 0x00, 0xFF, 0xFF,
    0xFD, 0xFF, 0xFE, 0xFF, 0x00, 0x00, 0x02, 0x00,
    0x04, 0x00, 0x02, 0x00, 0x00, 0x00, 0xFE, 0xFF,
    0xFD, 0xFF, 0xFA, 0xFF, 0xFF, 0xFF, 0x01, 0x00,
    0x04, 0x00, 0x08, 0x00, 0x02, 0x00, 0xFF, 0xFF,
    0xFE, 0xFF, 0xFB, 0xFF,
};
u8 D_8009B074[72] asm("D_8009B074") = {
    0x00, 0x00, 0x01, 0x00, 0x00, 0x80, 0x01, 0x00,
    0x00, 0x80, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00,
    0x00, 0x00, 0x02, 0x00, 0x00, 0x80, 0x02, 0x00,
    0x00, 0x80, 0x02, 0x00, 0x00, 0x00, 0x03, 0x00,
    0x00, 0x00, 0x03, 0x00, 0x00, 0x80, 0x03, 0x00,
    0x00, 0x00, 0x04, 0x00, 0x00, 0x80, 0x04, 0x00,
    0x00, 0x00, 0x05, 0x00, 0x00, 0x80, 0x05, 0x00,
    0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x07, 0x00,
    0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x09, 0x00,
};
u8 D_8009B0BC[72] asm("D_8009B0BC") = {
    0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00,
    0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x05, 0x00,
    0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x0A, 0x00,
    0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x0A, 0x00,
    0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x0A, 0x00,
    0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x0A, 0x00,
    0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x0A, 0x00,
    0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x0A, 0x00,
    0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x0A, 0x00,
};
u8 D_8009B104[64] asm("D_8009B104") = {
    0x00, 0x00, 0x01, 0x00, 0x00, 0x80, 0x01, 0x00,
    0x00, 0x00, 0x02, 0x00, 0x00, 0x40, 0x02, 0x00,
    0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x03, 0x00,
    0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00,
    0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x05, 0x00,
    0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x06, 0x00,
    0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x07, 0x00,
    0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x08, 0x00,
};
