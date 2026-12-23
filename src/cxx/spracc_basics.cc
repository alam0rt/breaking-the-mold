/*
 * Drawing objects: access to a sprite's drawing settings, and the start of the
 * list of flat shapes.
 *
 * @symbol __9ShapeLists    InitSpriteObject
 * @symbol _vt.8Drawable    D_8001039C
 * @symbol _vt.9ShapeList   D_80010344
 */
#include "game.hh"

struct ShapeList : Drawable {
    void *shapes; u8 p14[0x40]; u8 blend;   /* 10, 54 */
    ShapeList(s16 z);
    void Draw();
};
ShapeList::ShapeList(s16 z) : Drawable(z) {
    shapes = 0;
    blend = 0;
}
extern "C" void SetRenderSpriteFlag54(ShapeList *s, u8 blend) { s->blend = blend; }
extern "C" void SetRenderSpriteVRAMOrigin(ShapeList *s, void *shapes) { s->shapes = shapes; }
u16 SpriteContext::Clut() { return clutUsed; }
void SpriteContext::GetTexturePlace(u8 *u, u8 *v) {
    *u = texU;
    *v = texV;
}
u16 SpriteContext::TexturePage() { return tpage; }
u8 SpriteContext::SeeThrough() { return seeThrough; }
u8 SpriteContext::Ghost() { return ghost; }
void SpriteContext::SetSeeThroughTo(u8 on) { seeThrough = on; }
void SpriteContext::SetGhost(u8 on) { ghost = on; }
void SpriteContext::SetPivot(s16 x, s16 y) {
    pivotX = x;
    pivotY = y;
}
u16 SpriteContext::Angle() { return angle; }
void SpriteContext::SetAngle(u16 angle) { this->angle = angle; }
s32 SpriteContext::ScaleY() { return sy; }
s32 SpriteContext::ScaleX() { return sx; }
void SpriteContext::SetScaleY(s32 scale) { sy = scale; }
void SpriteContext::SetScaleX(s32 scale) { sx = scale; }
void SpriteContext::SetScale(s32 scale) {
    sx = scale;
    sy = scale;
}
void SpriteContext::SetShaded(u8 on) { shaded = on; }
void SpriteContext::GetColour(u8 *r, u8 *g, u8 *b) {
    *r = this->r;
    *g = this->g;
    *b = this->b;
}
void SpriteContext::SetColourTo(u8 r, u8 g, u8 b) { SetColour(r, g, b); }
void SpriteContext::SetClut(u16 clut) { clutUsed = clut; }
void SpriteContext::SetTexture(u16 tpage, u8 u, u8 v) {
    ownsVram = 1;
    this->tpage = (tpage & 0xFF9F) | (this->tpage & 0x60);
    texU = u;
    texV = v;
}
void SpriteContext::SetBlendMode(u8 mode) { SetBlend(mode); }
