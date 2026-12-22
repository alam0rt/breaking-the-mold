#include "common.h"
#include "functions.h"
#include "Game/sprite_records.h"

extern void *PRIM_OBJECT_BASE_VTABLE asm("D_8001039C");
extern u8 *g_pBlbHeapBase;
extern void RenderTilemapHorizontalScroll(TilemapLayerRenderObject *e);
extern void RenderTilemapVerticalScroll(TilemapLayerRenderObject *e);
extern void SetupTilemapPrimitives(TilemapLayerRenderObject *e);

BasicPrimObject *InitBasicEntityWithVtable(BasicPrimObject *p, u16 val) {
    p->vtable = &PRIM_OBJECT_BASE_VTABLE;
    p->id = val;
    p->x = 0;
    p->y = 0;
    p->width = 0;
    p->height = 0;
    p->enabled = 1;
    return p;
}

INCLUDE_ASM("asm/nonmatchings/sprite", PrepareSpriteVRAMSlotForContext);

/* InitSpriteContextDefaults @ 0x80015614 — zero-init a sprite render context +
 * install default vtable (+0xC), 1.0 scale (0x10000 @ +0x1C/+0x20), white tint
 * (+0x34..0x36=0x40); id@+0x8, +0xA/+0x33=1. The ROM writes +0xC/+0x4/+0x6
 * TWICE (a base-init prologue — vtable D_8001039C — then the sprite override
 * to D_80010384), but cc1 2.7.2 dead-store-eliminates literal double
 * assignments, so verbatim C collapses to one store each. The surviving dupes
 * come from an inlined base-init helper whose exact source isn't recoverable
 * here. Shelved. */
INCLUDE_ASM("asm/nonmatchings/sprite", InitSpriteContextDefaults);

INCLUDE_ASM("build/cxx", FreeTextureResource); /* src/cxx/sprite.cc */

INCLUDE_ASM("asm/nonmatchings/sprite", RenderSpriteOrScaledQuad);

/* PSY-Q RECT (libgpu): 8-byte rectangle for VRAM transfers (same local
 * definition pattern as layer.c / effects.c). */
typedef struct SpriteUploadRect {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} SpriteUploadRect;

extern void LoadImage(SpriteUploadRect *r, u_long *p);

/* Upload the sprite context's decoded pixel buffer into its reserved VRAM
 * slot (+0x10/+0x12), if one was reserved (+0x2E). The transfer width is in
 * 16-bit VRAM words: mode (+0x32) 0 = 4-bit ((w+1)>>2), 1 = 8-bit
 * ((w+1)>>1), else 16-bit direct, then rounded up to even. */
void UploadTextureToVRAM(u8 *c, u_long *pixels) {
    s32 w;

    if (c[0x2E] != 0) {
        SpriteUploadRect r;
        u8 mode;
        r.x = *(u16 *)(c + 0x10);
        r.y = *(u16 *)(c + 0x12);
        mode = c[0x32];
        if (mode == 0) {
            w = (*(s16 *)(c + 0x4) + 1) >> 2;
        } else if (mode == 1) {
            w = (*(s16 *)(c + 0x4) + 1) >> 1;
        } else {
            w = *(u16 *)(c + 0x4);
        }
        r.w = (w + 1) & 0xFFFE;
        r.h = *(u16 *)(c + 0x6);
        LoadImage(&r, pixels);
    }
}

extern void LoadClut(u_long *p, s32 x, s32 y);
extern void DrawSync(s32 mode);

/* Upload the sprite context's palette into its CLUT slot (+0x18/+0x1A),
 * skipped when no CLUT id (+0x26) or in 16-bit direct colour (+0x32 == 2).
 * With the stp flag (+0x38) set, the palette is first copied into a heap
 * temp with the STP bit forced on every entry except index 0, so the
 * sprite participates in semi-transparency; the temp is freed after a
 * DrawSync. 4-bit palettes upload as a 16x1 LoadImage, 8-bit via LoadClut. */
void UploadCLUTToVRAM(u8 *c, u16 *palette) {
    u16 *clut;
    u8 mode;
    u16 n;
    u16 i;

    if (*(u16 *)(c + 0x26) == 0) {
        return;
    }
    mode = c[0x32];
    if (mode == 2) {
        return;
    }
    clut = palette;
    if (c[0x38] != 0) {
        n = (mode == 0) ? 0x10 : 0x100;
        clut = (u16 *)AllocateFromHeap(g_pBlbHeapBase, 2, n, 0);
        clut[0] = palette[0];
        for (i = 1; i < n; i++) {
            clut[i] = palette[i] | 0x8000;
        }
    }
    if (c[0x32] == 0) {
        SpriteUploadRect r;
        r.x = *(u16 *)(c + 0x18);
        r.y = *(u16 *)(c + 0x1A);
        r.w = 0x10;
        r.h = 1;
        LoadImage(&r, (u_long *)clut);
    } else {
        LoadClut((u_long *)clut, *(s16 *)(c + 0x18), *(s16 *)(c + 0x1A));
    }
    if (c[0x38] != 0) {
        DrawSync(0);
        FreeFromHeap(g_pBlbHeapBase, (u8 *)clut, 0, 0);
    }
}

INCLUDE_ASM("asm/nonmatchings/sprite", InitTilemapLayerRendering);

INCLUDE_ASM("asm/nonmatchings/sprite", FreeMultiAllocResource);

void RenderTilemapLayerWithScroll(TilemapLayerRenderObject *e) {
    u8 idx;
    RenderTilemapHorizontalScroll(e);
    RenderTilemapVerticalScroll(e);
    SetupTilemapPrimitives(e);
    idx = g_pBlbHeapBase[0xA088];
    e->frameScroll[idx].x = -e->scrollX >> 4;
    e->frameScroll[idx].y = -e->scrollY >> 4;
}

INCLUDE_ASM("asm/nonmatchings/sprite", RenderTilemapHorizontalScroll);

INCLUDE_ASM("asm/nonmatchings/sprite", RenderTilemapVerticalScroll);

INCLUDE_ASM("asm/nonmatchings/sprite", SetupTilemapPrimitives);

INCLUDE_ASM("asm/nonmatchings/sprite", RenderTilemapSprites16x16);

INCLUDE_ASM("asm/nonmatchings/sprite", InitTilemapLayer16x16);

INCLUDE_ASM("asm/nonmatchings/sprite", FreeResourceType2);

INCLUDE_ASM("asm/nonmatchings/sprite", RenderTilemapPrimitivesWithBounds);

INCLUDE_ASM("asm/nonmatchings/sprite", InitTileLayerPrimitives);

INCLUDE_ASM("asm/nonmatchings/sprite", FreeResourceType3);

INCLUDE_ASM("asm/nonmatchings/sprite", RenderTilemapWithWrapAround);

