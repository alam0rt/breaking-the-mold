/*
 * Putting a sprite's pixels and palette in video memory.
 *
 * @symbol __4BareUs  InitBasicEntityWithVtable
 * @symbol _vt.4Bare  D_8001039C
 */
#include "game.hh"
#include "screen.hh"
#include "layers.hh"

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
extern "C" void LoadImage(VramRect *r, void *pixels);
extern "C" void LoadClut(void *colours, s32 x, s32 y);

void SpriteContext::UploadPixels(void *pixels) {
    if (ownsVram) {
        VramRect r;
        s32 w;
        r.x = vram.x;
        r.y = vram.y;
        if (depth == 0) w = (width + 1) >> 2;
        else if (depth == 1) w = (width + 1) >> 1;
        else w = (u16)width;
        r.w = (w + 1) & 0xFFFE;
        r.h = height;
        LoadImage(&r, pixels);
    }
}
void SpriteContext::UploadPalette(void *palette) {
    if (!clutUsed) return;
    if (depth == 2) return;
    u16 *shown = (u16 *)palette;
    if (ghost) {                           /* every colour but the first see-through */
        u16 n = depth == 0 ? 16 : 256;
        shown = (u16 *)AllocateFromHeap(g_pBlbHeapBase, 2, n, 0);
        shown[0] = ((u16 *)palette)[0];
        for (u16 i = 1; i < n; i++) shown[i] = ((u16 *)palette)[i] | 0x8000;
    }
    if (depth == 0) {
        VramRect r;
        r.x = clut.x;
        r.y = clut.y;
        r.w = 16;
        r.h = 1;
        LoadImage(&r, shown);
    } else {
        LoadClut(shown, clut.x, clut.y);
    }
    if (ghost) {
        DrawSync(0);
        FreeFromHeap(g_pBlbHeapBase, shown, 0, 0);
    }
}
void BigGrid::Draw() {
    ScrollX();
    ScrollY();
    Queue();
    u8 n = SCREEN->buffer;
    seen[n].x = -drawX >> 4;
    seen[n].y = -drawY >> 4;
}
