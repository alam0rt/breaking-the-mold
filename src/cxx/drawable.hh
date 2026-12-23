/*
 * What the drawing list holds: things that queue commands for the drawing chip.
 * SpriteContext, a sprite in video memory, is the commonest.
 */
#ifndef DRAWABLE_HH
#define DRAWABLE_HH
#include "gpu.hh"
#include "sprite.hh"

extern "C" s32 GetTPage(u8 depth, s32 blend, s32 x, s32 y);
/* Anything on the render list; vtable pointer at +0x0C, draw first. */
struct Drawable {
    s16 drawX, drawY, width, height, z; u8 visible, p0B;
    Drawable(s16 depthKey);
    HEAP_DELETE
    void Cover(s16 l, s16 t, s16 wide, s16 high) { drawX = l; drawY = t; width = wide; height = high; }
    virtual void Draw() { }
};
struct SpriteContext : Drawable {
    VramRect vram;                          /* 10 */
    Point clut; s32 sx, sy;                 /* 18, 1C */
    u16 tpage, clutUsed; u16 angle; s16 pivotX, pivotY; /* 24, 26 */
    u8 ownsVram, ownsAny;                   /* 2E, 2F */
    u8 texU, texV, depth, shaded;                  /* 32 */
    u8 r, g, b, seeThrough, ghost, p39[3];           /* 34 */
    SpriteContext(s16 depthKey);
    SpriteContext(s16 depthKey, s16 w, s16 h, u8 bits);
    void Draw() asm("RenderSpriteOrScaledQuad");
    virtual ~SpriteContext();
    /* What is written in the class. The compiler left a copy of each at the end of
       sprite_context.cc, so this is all of it, in its order. */
    void SetBlend(u8 mode) { tpage = GetTPage(depth, mode, vram.X() & ~0x3F, vram.Y() & ~0xFF); }
    void SetTexture(u16 page, u8 u, u8 v) {
        ownsVram = 1;
        tpage = (page & 0xFF9F) | (tpage & 0x60);
        texU = u;
        texV = v;
    }
    void SetClut(u16 clut) { clutUsed = clut; }
    void SetColour(u8 red, u8 green, u8 blue) { r = red; g = green; b = blue; }
    void GetColour(u8 *red, u8 *green, u8 *blue) { *red = r; *green = g; *blue = b; }
    void SetShaded(u8 on) { shaded = on; }
    void SetScale(s32 scale) { sx = scale; sy = scale; }
    void SetScaleX(s32 scale) { sx = scale; }
    void SetScaleY(s32 scale) { sy = scale; }
    s32 ScaleX() { return sx; }
    s32 ScaleY() { return sy; }
    void SetAngle(u16 to) { angle = to; }
    u16 Angle() { return angle; }
    void SetPivot(s16 x, s16 y) { pivotX = x; pivotY = y; }
    void SetGhost(u8 on) { ghost = on; }
    void SetSeeThrough(u8 on) { seeThrough = on; }
    u8 Ghost() { return ghost; }
    u8 SeeThrough() { return seeThrough; }
    u16 TexturePage() { return tpage; }
    void GetTexturePlace(u8 *u, u8 *v) { *u = texU; *v = texV; }
    u16 Clut() { return clutUsed; }
    void UploadPixels(void *pixels) asm("UploadTextureToVRAM");
    void UploadPalette(void *palette) asm("UploadCLUTToVRAM");
};
static inline void SetStyle(SpriteContext *const c, u8 seeThrough, u8 r, u8 g, u8 b, s16 z) {
    c->seeThrough = seeThrough;
    c->r = r;
    c->g = g;
    c->b = b;
    c->z = z;
}
/* A sprite of which every picture is in video memory at once. */
struct FrameRef {
    void *data;
    FrameRef();
    FrameRef(u32 id);
    void Set(u32 id) asm("FindOrderingTableSlotById");
    u8 IsSet() asm("SpriteSlotRefIsSet");
    Point Size() asm("SpriteSlotRefGetSize");
    u16 Count() asm("GetSpriteFrameCount");
    Frame *FrameAt(u16 n) asm("GetSpriteFrameDataByIndex");
    void ShowOn(SpriteContext *s, u16 n) asm("SetupSpriteFromFrame");
};

#endif
