/* =============================================================================
 * InitGridLineEntity.c  --  PC-port grid-line child entity ctor
 * =============================================================================
 * Builds one of the "grid line" child sprites (levels 4 / 8 / 17). The spawn
 * record lands at +0x78 (pFrameTable slot, reused here as the record pointer):
 * +0x8/+0xA are its world position and +0xC a tilemap layer index.
 *
 * When `useLayerPos` is set the position is re-resolved from that layer via
 * SetEntitySpawnData (tilemap layers move, so the grid must follow), the
 * identity world-position move callbacks are installed, and the sprite tint is
 * dropped to 0x40 grey.
 *
 * Transcribed from asm/nonmatchings/effects/InitGridLineEntity.s (0x80035EBC).
 * Stubbing this ctor left an uninitialised child entity on the render list and
 * segfaulted level 4.
 * ========================================================================== */
#include "common.h"
#include "globals.h"
#include "Game/entity.h"
#include "Game/spracc_records.h"

extern void InitEntityStruct(void *entity, s16 allocSize);
extern void *SetEntitySpawnData(void *dst, void *src, u32 layerIndex);
extern s32 GetWorldPositionX(Entity *entity, s16 localX);
extern s32 GetWorldPositionY(Entity *entity, s16 localY);
extern void InitGridSpriteContext(Entity *e, s16 z);        /* still-asm (weak stub) */
extern void CheckChildEntityOffscreenDespawn(void);         /* still-asm (weak stub) */

extern u8 VT_GRID_LINE[] asm("D_80010A10");

Entity *InitGridLineEntity(Entity *e, void *record, s16 z, u8 useLayerPos, s32 parallax) {
    u8 *tail = (u8 *)e;
    u8 *rec;
    u16 pos[2];

    InitEntityStruct(e, 0x44C);
    e->collisionVtable = VT_GRID_LINE;
    e->scaleParallaxX = parallax;
    e->scaleParallaxY = parallax;

    e->tickMarker = -0x10000;
    e->tickCallback = (EntityCallback)CheckChildEntityOffscreenDespawn;

    e->pFrameTable = record;
    InitGridSpriteContext(e, z);

    rec = (u8 *)e->pFrameTable;
    e->worldX = *(u16 *)(rec + 8);
    e->worldY = *(u16 *)(rec + 10);

    if (useLayerPos != 0) {
        rec = (u8 *)e->pFrameTable;
        SetEntitySpawnData(pos, g_pGameState, *(u16 *)(rec + 0xC));
        e->worldX = pos[0];
        e->worldY = pos[1];

        e->moveMarkerX = -0x10000;
        e->moveCallbackX = (EntityCoordCallback)GetWorldPositionX;
        e->moveMarkerY = -0x10000;
        e->moveCallbackY = (EntityCoordCallback)GetWorldPositionY;

        ((RenderSpriteObj *)e->spriteContext)->r = 0x40;
        ((RenderSpriteObj *)e->spriteContext)->g = 0x40;
        ((RenderSpriteObj *)e->spriteContext)->b = 0x40;
    }

    tail[0x7C] = 0;
    return e;
}
