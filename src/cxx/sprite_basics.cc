/*
 * Putting a sprite's pixels and palette in video memory.
 *
 * @symbol __4BareUs  InitBasicEntityWithVtable
 * @symbol _vt.4Bare  D_8001039C
 */
#include "game.hh"

/* A Drawable whose constructor was not inlined. */
struct Bare { s16 x, y, w, h, z; u8 visible, p0B; Bare(u16 depthKey); virtual void Draw(); };
Bare::Bare(u16 depthKey) {
    z = depthKey;
    x = 0;
    y = 0;
    w = 0;
    h = 0;
    visible = 1;
}
struct Screen { u8 p00[0xA088]; u8 buffer; };
/* Tile maps of big tiles; see tile_grids.cc. */
struct BigMap : Drawable {
    u8 p10[0x40]; Point seen[2];            /* 50 */
    void ScrollX() asm("RenderTilemapHorizontalScroll");
    void ScrollY() asm("RenderTilemapVerticalScroll");
    void Queue() asm("SetupTilemapPrimitives");
};
extern "C" {
void LoadImage(VramRect *r, void *pixels);
void LoadClut(void *colours, s32 x, s32 y);
void DrawSync(s32 mode);

void UploadTextureToVRAM(SpriteContext *s, void *pixels) {
    if (s->ownsVram) {
        VramRect r;
        s32 w;
        r.x = s->vram.x;
        r.y = s->vram.y;
        if (s->depth == 0) w = (s->width + 1) >> 2;
        else if (s->depth == 1) w = (s->width + 1) >> 1;
        else w = (u16)s->width;
        r.w = (w + 1) & 0xFFFE;
        r.h = s->height;
        LoadImage(&r, pixels);
    }
}
void UploadCLUTToVRAM(SpriteContext *s, u16 *palette) {
    if (!s->clutUsed) return;
    if (s->depth == 2) return;
    u16 *shown = palette;
    if (s->ghost) {                           /* every colour but the first see-through */
        u16 n = s->depth == 0 ? 16 : 256;
        shown = (u16 *)AllocateFromHeap(g_pBlbHeapBase, 2, n, 0);
        shown[0] = palette[0];
        for (u16 i = 1; i < n; i++) shown[i] = palette[i] | 0x8000;
    }
    if (s->depth == 0) {
        VramRect r;
        r.x = ((Point *)s->clut)->x;
        r.y = ((Point *)s->clut)->y;
        r.w = 16;
        r.h = 1;
        LoadImage(&r, shown);
    } else {
        LoadClut(shown, ((Point *)s->clut)->x, ((Point *)s->clut)->y);
    }
    if (s->ghost) {
        DrawSync(0);
        FreeFromHeap(g_pBlbHeapBase, shown, 0, 0);
    }
}
void RenderTilemapLayerWithScroll(BigMap *m) {
    m->ScrollX();
    m->ScrollY();
    m->Queue();
    u8 n = ((Screen *)g_pBlbHeapBase)->buffer;
    m->seen[n].x = -m->drawX >> 4;
    m->seen[n].y = -m->drawY >> 4;
}
}
