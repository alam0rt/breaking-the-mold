#ifndef VRAM_OVERLAY_HH
#define VRAM_OVERLAY_HH
/*
 * Shows a one-pixel copy of the screen in a spare corner of texture memory, so
 * the game can tell what was drawn at that place. Some files inline the
 * constructor or destructor and others need a copy of them, hence the macros.
 */
#include "game.hh"
#include "screen.hh"
extern "C" void StoreImage(VramRect *r, void *p);
struct VRAMOverlay : PlainObject {
    u8 allocated, p11; u16 tpage; u8 u, v;  /* 10, 12, 14 */
    VramRect vram; u8 p1E[2];               /* 16 */
    DrArea fullArea[2], area[2]; DrOffset noOffset[2], offset[2]; /* 20, 38, 50, 68 */
    DrMode mode[2]; Sprt sprt[2]; TilePrim1 dot[2]; /* 80, 90, B8 */
    HEAP_DELETE
    s32 VramX() { return vram.x; }
    s32 VramY() { return vram.y; }
    VRAMOverlay();
    ~VRAMOverlay();
    void Draw();
    u8 HitsKeyColour();
    u8 IsKeyColour() asm("CheckVRAMSlotPixelColor");
};
#define VRAM_OVERLAY_CTOR VRAMOverlay::VRAMOverlay() : PlainObject(1999) { \
    allocated = g_pBlbHeapBase->TakeTexture(&vram, 2, 8, 16); \
    if (allocated) { \
        tpage = GetTPage(2, 0, VramX() & ~0x3F, VramY() & ~0xFF); \
        u = vram.x & 0x3F; \
        v = vram.y; \
    } \
}
#define VRAM_OVERLAY_DTOR VRAMOverlay::~VRAMOverlay() { if (allocated) g_pBlbHeapBase->FreeTexture(vram); }
#endif
