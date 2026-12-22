/* Shared by effects.cc, which inlines the destructor, and effects_overlay.cc. */
extern "C" { void StoreImage(VramRect *r, void *p); s32 DrawSync(s32 mode); }
struct VRAMOverlay : Drawable {
    u8 allocated, p11[5];                   /* 10 */
    VramRect vram;                          /* 16 */
    HEAP_DELETE
    void Draw();
    u8 HitsKeyColour();
    ~VRAMOverlay();
};
#define VRAM_OVERLAY_DTOR_BODY { if (allocated) FreeVRAMSlot(g_pBlbHeapBase, vram); }
