/* Shared by effects.cc, which inlines the destructor, and effects_overlay.cc. */
struct VRAMOverlay : Drawable {
    u8 allocated, p11[5];                   /* 10 */
    VramRect vram;                          /* 16 */
    HEAP_DELETE
    void Draw();
    ~VRAMOverlay();
};
#define VRAM_OVERLAY_DTOR_BODY { if (allocated) FreeVRAMSlot(g_pBlbHeapBase, vram); }
