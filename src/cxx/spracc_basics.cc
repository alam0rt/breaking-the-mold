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
extern "C" {
void SetRenderSpriteFlag54(ShapeList *s, u8 blend) { s->blend = blend; }
void SetRenderSpriteVRAMOrigin(ShapeList *s, void *shapes) { s->shapes = shapes; }
u16 GetRenderSpriteClut(SpriteContext *s) { return s->clutUsed; }
void GetRenderSpriteTexPageBytes(SpriteContext *s, u8 *u, u8 *v) {
    *u = s->texU;
    *v = s->texV;
}
u16 GetRenderSpriteTPage(SpriteContext *s) { return s->tpage; }
u8 GetRenderSpriteSemiTrans(SpriteContext *s) { return s->seeThrough; }
u8 GetRenderSpriteSemiTrans2(SpriteContext *s) { return s->ghost; }
void SetRenderSpriteSemiTrans(SpriteContext *s, u8 on) { s->seeThrough = on; }
void SetRenderSpriteSemiTrans2(SpriteContext *s, u8 on) { s->ghost = on; }
void SetRenderSpriteRotationPivot(SpriteContext *s, s16 x, s16 y) {
    s->pivotX = x;
    s->pivotY = y;
}
u16 GetRenderSpriteRotation(SpriteContext *s) { return s->angle; }
void SetRenderSpriteRotation(SpriteContext *s, u16 angle) { s->angle = angle; }
s32 GetRenderSpriteScaleY(SpriteContext *s) { return s->sy; }
s32 GetRenderSpriteScaleX(SpriteContext *s) { return s->sx; }
void SetRenderSpriteScaleY(SpriteContext *s, s32 scale) { s->sy = scale; }
void SetRenderSpriteScaleX(SpriteContext *s, s32 scale) { s->sx = scale; }
void SetRenderSpriteScaleUniform(SpriteContext *s, s32 scale) {
    s->sx = scale;
    s->sy = scale;
}
void SetRenderSpriteColorModulate(SpriteContext *s, u8 on) { s->shaded = on; }
void GetRenderSpriteColor(SpriteContext *s, u8 *r, u8 *g, u8 *b) {
    *r = s->r;
    *g = s->g;
    *b = s->b;
}
void SetRenderSpriteColor(SpriteContext *s, u8 r, u8 g, u8 b) { s->SetColour(r, g, b); }
void SetRenderSpriteClut(SpriteContext *s, u16 clut) { s->clutUsed = clut; }
void SetRenderSpriteTPageAndTexBytes(SpriteContext *s, u16 tpage, u8 u, u8 v) {
    s->ownsVram = 1;
    s->tpage = (tpage & 0xFF9F) | (s->tpage & 0x60);
    s->texU = u;
    s->texV = v;
}
void SetSpriteTPageFromVRAMCoords(SpriteContext *s, u8 mode) { s->SetBlend(mode); }
}
