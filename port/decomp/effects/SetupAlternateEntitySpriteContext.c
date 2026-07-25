/* =============================================================================
 * SetupAlternateEntitySpriteContext.c  --  PC-port rope/path sprite context
 * =============================================================================
 * Builds the segmented sprite context for the "alternate" entity on level 5
 * (transcribed from asm/nonmatchings/effects/SetupAlternateEntitySpriteContext.s
 * @ 0x80033EF4). The entity's def record picks a sprite whose frame-data blob
 * starts with a kind word; that word selects one of two closely related
 * contexts:
 *
 *   rope   (kind 0x00180104 / 0x1498810C): 0x60-byte context, vtable
 *          D_80010B00 (RenderRopeSegments), three per-segment arrays
 *          (0x34/0x34/0x02 bytes each), plus a small companion entity on the
 *          X-position list;
 *   path   (anything else): 0x5C-byte context, vtable D_80010B00's sibling
 *          D_80010AE8 (RenderPathEntitySegments), two per-segment arrays and
 *          no companion.
 *
 * Both then allocate the shared per-pixel work buffer at +0xB0, sized
 * roundedWidth * height, with the count cached at +0xD4.
 *
 * NOTE (PC): the ROM calls InitSpriteContextWrapper(&ctx, spriteId), but the
 * matched C for that wrapper in src/blbacc.c takes ONE parameter -- it
 * byte-matches only because $a1 passes through to InitSpriteContext untouched
 * on MIPS. On PC the second argument would be garbage, so this calls
 * InitSpriteContext(&ctx, spriteId) directly, which is what the ROM actually
 * ends up doing.
 * ========================================================================== */
#include "common.h"
#include "globals.h"
#include "Game/entity.h"
#include "Game/blbacc_records.h"
#include <stdint.h>

extern s32   InitSpriteContext(void *ctx, u32 spriteId);
extern u8   *AllocateFromHeap(void *heap, u32 size, u32 count, u8 flag);
extern u8   *PrepareSpriteVRAMSlotForContext(void *ctx, s16 zOrder, s16 width, s16 height, u8 mode);
extern void  GetEntitySpawnData(u8 *base, u32 layerIndex, u8 **outPtr, u16 *outWidth);
extern void  InitBasicEntityWithVtable(void *p, u16 val);
extern void  AddToXPositionList(void *gs, void *entity);

extern u8 VT_ROPE_SEGMENTS[]  asm("D_80010B00");
extern u8 VT_PATH_SEGMENTS[]  asm("D_80010AE8");
extern u8 VT_DEPTH_FLUSH[]    asm("D_80010AD8");

extern u32 D_8009B144[];      /* sprite-id table indexed by def record[0] */

void SetupAlternateEntitySpriteContext(Entity *e) {
    u8 *tail = (u8 *)e;
    u8 *rec  = *(u8 **)(tail + 0x100);
    SpriteContext sc;
    u8 *src;
    s32 kind;
    s32 roundedW;
    s16 height;
    u16 recW;
    s32 lim, f4, f20;
    u8 *c;
    s32 segs;

    InitSpriteContext(&sc, D_8009B144[*(s32 *)(rec + 0)]);
    src      = (u8 *)(uintptr_t)sc.frameData;
    roundedW = ((s32)sc.width + 3) & 0xFFFC;
    height   = (s16)sc.height;
    /* The ROM dereferences frameData unguarded; on PSX a failed sprite lookup
     * leaves it 0 and reading address 0 quietly returns kernel bytes rather
     * than faulting, so the kind test just falls through to the path variant.
     * That address is unmapped on PC, so make the fall-through explicit. */
    kind     = (src != NULL) ? *(s32 *)src : 0;

    rec  = *(u8 **)(tail + 0x100);
    recW = *(u16 *)(rec + 0x1C);
    lim  = *(s32 *)(rec + 0x38);
    f4   = *(s32 *)(rec + 0x04);
    f20  = *(s32 *)(rec + 0x20);

    if (kind == 0x00180104 || kind == 0x1498810C) {
        /* ---- rope variant ---- */
        c = AllocateFromHeap(g_pBlbHeapBase, 0x60, 1, 0);
        PrepareSpriteVRAMSlotForContext(c, (s16)(recW + 1), (s16)roundedW, height, 1);
        c[0x5B] = (u8)((u32)lim < (u32)recW);
        *(void **)(c + 0x0C) = VT_ROPE_SEGMENTS;

        GetEntitySpawnData((u8 *)g_pGameState, f4 & 0xFFFF,
                           (u8 **)(c + 0x54), (u16 *)(c + 0x58));
        GetEntitySpawnData((u8 *)g_pGameState, f20 & 0xFFFF,
                           (u8 **)(c + 0x4C), (u16 *)(c + 0x50));

        segs = *(s16 *)(c + 0x58) - 1;
        /* PC guard: the ROM relies on the MIPS divide trap here; a zero-length
         * segment list would divide by zero rather than fault usefully. */
        c[0x5A] = (u8)(segs != 0 ? roundedW / segs : 0);
        *(u8 **)(c + 0x3C) = AllocateFromHeap(g_pBlbHeapBase, 0x34, (u32)segs, 0);
        *(u8 **)(c + 0x40) = AllocateFromHeap(g_pBlbHeapBase, 0x34, (u32)segs, 0);
        *(u8 **)(c + 0x48) = AllocateFromHeap(g_pBlbHeapBase, 0x02, (u32)segs, 0);
        c[0x5C] = 1;
        c[0x5D] = 0;
        e->spriteContext = c;
        c[0x5D] = (u8)(kind == 0x1498810C);

        {
            u8 *companion = AllocateFromHeap(g_pBlbHeapBase, 0x10, 1, 0);
            rec = *(u8 **)(tail + 0x100);
            InitBasicEntityWithVtable(companion, (u16)(*(u16 *)(rec + 0x1C) - 1));
            *(void **)(companion + 0x0C) = VT_DEPTH_FLUSH;
            *(u8 **)(tail + 0x104) = companion;
            AddToXPositionList(g_pGameState, companion);
            tail[0x108] = 1;
        }
    } else {
        /* ---- path variant ---- */
        c = AllocateFromHeap(g_pBlbHeapBase, 0x5C, 1, 0);
        PrepareSpriteVRAMSlotForContext(c, (s16)(recW + 2), (s16)roundedW, height, 1);
        c[0x57] = (u8)((u32)lim < (u32)recW);
        *(void **)(c + 0x0C) = VT_PATH_SEGMENTS;

        GetEntitySpawnData((u8 *)g_pGameState, f4 & 0xFFFF,
                           (u8 **)(c + 0x50), (u16 *)(c + 0x54));
        GetEntitySpawnData((u8 *)g_pGameState, f20 & 0xFFFF,
                           (u8 **)(c + 0x48), (u16 *)(c + 0x4C));

        segs = *(s16 *)(c + 0x54) - 1;
        c[0x56] = (u8)(segs != 0 ? roundedW / segs : 0);
        *(u8 **)(c + 0x3C) = AllocateFromHeap(g_pBlbHeapBase, 0x34, (u32)segs, 0);
        *(u8 **)(c + 0x40) = AllocateFromHeap(g_pBlbHeapBase, 0x34, (u32)segs, 0);
        c[0x58] = 0;
        e->spriteContext = c;
        c[0x58] = (u8)(kind == 0x08148080);
        tail[0x108] = 0;
        *(s32 *)(tail + 0x104) = 0;
    }

    /* ---- shared per-pixel work buffer ---- */
    {
        s32 n = (s32)(s16)roundedW * height;
        *(s32 *)(tail + 0xD4) = n;
        *(u8 **)(tail + 0xB0) = AllocateFromHeap(g_pBlbHeapBase, 1, (u32)n, 0);
    }
}
