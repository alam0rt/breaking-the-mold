/*
 * What the drawing list holds: things that queue commands for the drawing chip.
 * SpriteContext, a sprite in video memory, is the commonest.
 */
#ifndef DRAWABLE_HH
#define DRAWABLE_HH
#include "sprite.hh"

extern "C" s32 GetTPage(u8 depth, s32 blend, s32 x, s32 y);
/* Anything on the render list; vtable pointer at +0x0C, draw first. */
struct Drawable {
    s16 drawX, drawY, width, height, z; u8 visible, p0B;
    Drawable() { }
    Drawable(s16 depthKey) { z = depthKey; drawX = 0; drawY = 0; width = 0; height = 0; visible = 1; }
    HEAP_DELETE
    void Cover(s16 l, s16 t, s16 wide, s16 high) { drawX = l; drawY = t; width = wide; height = high; }
    virtual void Draw();
};
struct SpriteContext : Drawable {
    VramRect vram;                          /* 10 */
    Point clut; s32 sx, sy;                 /* 18, 1C */
    u16 tpage, clutUsed; u16 angle; s16 pivotX, pivotY; /* 24, 26 */
    u8 ownsVram, ownsAny;                   /* 2E, 2F */
    u8 texU, texV, depth, shaded;                  /* 32 */
    u8 r, g, b, seeThrough, ghost, p39[3];           /* 34 */
    void SetSeeThrough(u8 on) { seeThrough = on; }
    void SetBlend(s32 mode) { tpage = GetTPage(depth, mode, vram.X() & ~0x3F, vram.Y() & ~0xFF); }
    void Setup(u8 a, u8 red, u8 green, u8 blue, s16 depthKey) { seeThrough = a; r = red; g = green; b = blue; z = depthKey; }
    void SetColour(u8 red, u8 green, u8 blue) { r = red; g = green; b = blue; }
    SpriteContext(s16 depthKey);
    SpriteContext(s16 depthKey, s16 w, s16 h, u8 bits);
    void Draw() asm("RenderSpriteOrScaledQuad");
    virtual ~SpriteContext();
    u16 Clut() asm("GetRenderSpriteClut");
    void GetTexturePlace(u8 *u, u8 *v) asm("GetRenderSpriteTexPageBytes");
    u16 TexturePage() asm("GetRenderSpriteTPage");
    u8 SeeThrough() asm("GetRenderSpriteSemiTrans");
    u8 Ghost() asm("GetRenderSpriteSemiTrans2");
    void SetSeeThroughTo(u8 on) asm("SetRenderSpriteSemiTrans");
    void SetGhost(u8 on) asm("SetRenderSpriteSemiTrans2");
    void SetPivot(s16 x, s16 y) asm("SetRenderSpriteRotationPivot");
    u16 Angle() asm("GetRenderSpriteRotation");
    void SetAngle(u16 angle) asm("SetRenderSpriteRotation");
    s32 ScaleY() asm("GetRenderSpriteScaleY");
    s32 ScaleX() asm("GetRenderSpriteScaleX");
    void SetScaleY(s32 scale) asm("SetRenderSpriteScaleY");
    void SetScaleX(s32 scale) asm("SetRenderSpriteScaleX");
    void SetScale(s32 scale) asm("SetRenderSpriteScaleUniform");
    void SetShaded(u8 on) asm("SetRenderSpriteColorModulate");
    void GetColour(u8 *r, u8 *g, u8 *b) asm("GetRenderSpriteColor");
    void SetColourTo(u8 r, u8 g, u8 b) asm("SetRenderSpriteColor");
    void SetClut(u16 clut) asm("SetRenderSpriteClut");
    void SetTexture(u16 tpage, u8 u, u8 v) asm("SetRenderSpriteTPageAndTexBytes");
    void SetBlendMode(u8 mode) asm("SetSpriteTPageFromVRAMCoords");
    void UploadPixels(void *pixels) asm("UploadTextureToVRAM");
    void UploadPalette(void *palette) asm("UploadCLUTToVRAM");
};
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
