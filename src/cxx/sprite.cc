/*
 * @symbol _vt.8Drawable       D_8001039C
 * @symbol _vt.13SpriteContext D_80010384
 * @symbol __13SpriteContexts  InitSpriteContextDefaults
 * @symbol _._13SpriteContext  FreeTextureResource
 * @symbol __13SpriteContextsssUc PrepareSpriteVRAMSlotForContext
 * @const RenderSpriteOrScaledQuad D_80010324
 */
#include "game.hh"

struct DrawLists { u8 p00[0x70]; u32 *layers; };
struct Screen { s16 w, h; u8 p04[0xA080]; DrawLists *lists; u8 buffer; };
#define SCREEN ((Screen *)g_pBlbHeapBase)
struct Sprt { u32 tag; u8 r, g, b, code; s16 x, y; u8 u, v; u16 clut; s16 w, h; };
struct PolyFT4 {
    u32 tag; u8 r, g, b, code;
    s16 x0, y0; u8 u0, v0; u16 clut;
    s16 x1, y1; u8 u1, v1; u16 tpage;
    s16 x2, y2; u8 u2, v2; u16 pad2;
    s16 x3, y3; u8 u3, v3; u16 pad3;
};
struct DrMode { u32 p[2]; };
struct Matrix { s16 m[3][3]; s32 t[3]; };
struct ShortVector { s16 x, y, z, pad; };
struct Vector { s32 x, y, z, pad; };

extern "C" {
u8 AllocateVRAMSlot(u8 *heap, VramRect *r, u8 depth, s16 w, s16 h);
u8 AllocateCLUTSlot(u8 *heap, void *clut, u8 depth);
u16 GetClut(s32 x, s32 y);
Sprt *AllocPrim20(u8 *heap);
DrMode *AllocPrim8(u8 *heap);
PolyFT4 *AllocPrim40(u8 *heap);
void SetSprt(void *p);
void SetPolyFT4(void *p);
void SetSemiTrans(void *p, s32 on);
void SetShadeTex(void *p, s32 off);
void SetDrawTPage(void *p, s32 dfe, s32 dtd, s32 tpage);
void AddPrim(void *list, void *p);
void SetTransMatrix(Matrix *m);
void SetRotMatrix(Matrix *m);
void RotMatrixZ(s32 angle, Matrix *m);
void RotTrans(ShortVector *in, Vector *out, s32 *flag);
}

SpriteContext::~SpriteContext() {
    if (ownsAny) {
        if (ownsVram) FreeVRAMSlot(g_pBlbHeapBase, vram);
        if (clutUsed) FreeCLUTSlot(g_pBlbHeapBase, clut);
    }
}

SpriteContext::SpriteContext(s16 depthKey) : Drawable(depthKey) {
    SetColour(0x40, 0x40, 0x40);
    seeThrough = 0;
    ghost = 0;
    ownsAny = 0;
    width = 0;
    height = 0;
    depth = 0;
    shaded = 1;
    sx = 0x10000;
    sy = 0x10000;
    angle = 0;
    pivotX = 0;
    pivotY = 0;
    ownsVram = 0;
    tpage = 0;
    texU = 0;
    texV = 0;
}

/* A sprite with its own piece of video memory. */
SpriteContext::SpriteContext(s16 depthKey, s16 w, s16 h, u8 bits) : Drawable(depthKey) {
    SetColour(0x40, 0x40, 0x40);
    seeThrough = 0;
    ghost = 0;
    ownsAny = 1;
    width = w;
    height = h;
    shaded = 1;
    depth = bits;
    sx = 0x10000;
    sy = 0x10000;
    angle = 0;
    pivotX = 0;
    pivotY = 0;
    ownsVram = AllocateVRAMSlot(g_pBlbHeapBase, &vram, depth, w, h);
    if (ownsVram) {
        SetBlend(0);
        if (depth == 0) texU = (vram.x & 0x3F) << 2;
        else if (depth == 1) texU = (vram.x & 0x3F) << 1;
        else texU = vram.x & 0x3F;
        texV = vram.y;
    }
    if (depth != 2 && AllocateCLUTSlot(g_pBlbHeapBase, clut, depth)) clutUsed = GetClut(((Point *)clut)->x, ((Point *)clut)->y);
    else clutUsed = 0;
}

/* An unscaled, unturned sprite is one plain packet; anything else is a quad. */
void SpriteContext::Draw() {
    if (!ownsVram) return;
    if (!visible) return;
    if (!width) return;
    if (!height) return;
    if (sx == 0x10000 && sy == 0x10000 && !angle) {
        if (drawX > SCREEN->w) return;
        if (drawY > SCREEN->h) return;
        if (drawX + width < 0) return;
        if (drawY + height < 0) return;
        Sprt *s = AllocPrim20(g_pBlbHeapBase);
        SetSprt(s);
        s->r = r;
        s->g = g;
        s->b = b;
        SetShadeTex(s, !shaded);
        SetSemiTrans(s, seeThrough || ghost);
        s->w = width;
        s->h = height;
        s->x = drawX;
        s->y = drawY;
        s->u = texU;
        s->v = texV;
        s->clut = clutUsed;
        AddPrim(SCREEN->lists->layers, s);
        DrMode *m = AllocPrim8(g_pBlbHeapBase);
        SetDrawTPage(m, 0, 0, tpage);
        AddPrim(SCREEN->lists->layers, m);
    } else {
        s16 w = width * sx >> 16;
        s16 h = height * sy >> 16;
        s16 du = 0;
        s16 dv = 0;
        if (drawX - 0x200 > SCREEN->w) return;
        if (drawY - 0x200 > SCREEN->h) return;
        if (drawX + w + 0x200 < 0) return;
        if (drawY + h + 0x200 < 0) return;
        PolyFT4 *p = AllocPrim40(g_pBlbHeapBase);
        SetPolyFT4(p);
        p->r = r;
        p->g = g;
        p->b = b;
        SetShadeTex(p, !shaded);
        SetSemiTrans(p, seeThrough || ghost);
        if (!angle) {
            s16 right = w + 1;
            s16 bottom = h + 1;
            p->x0 = drawX + 1;
            p->y0 = drawY + 1;
            p->x1 = drawX + right;
            p->y1 = drawY + 1;
            p->x2 = drawX + 1;
            p->y2 = drawY + bottom;
            p->x3 = drawX + right;
            p->y3 = drawY + bottom;
            if (sx > 0x1FFFF) du = -1;
            if (sy > 0x1FFFF) dv = -1;
        } else {
            Matrix m = { { { 0x1000, 0, 0 }, { 0, 0x1000, 0 }, { 0, 0, 0x1000 } }, { 0, 0, 0 } };
            SetTransMatrix(&m);
            RotMatrixZ(angle, &m);
            SetRotMatrix(&m);
            ShortVector v[4];
            v[0].x = drawX - pivotX;
            v[0].y = drawY - pivotY;
            v[0].z = 0;
            v[1].x = drawX + w - pivotX;
            v[1].y = drawY - pivotY;
            v[1].z = 0;
            v[2].x = drawX - pivotX;
            v[2].y = drawY + h - pivotY;
            v[2].z = 0;
            v[3].x = drawX + w - pivotX;
            v[3].y = drawY + h - pivotY;
            v[3].z = 0;
            Vector o0;
            s32 flag;
            RotTrans(&v[0], &o0, &flag);
            Vector o1;
            RotTrans(&v[1], &o1, &flag);
            Vector o2;
            RotTrans(&v[2], &o2, &flag);
            Vector o3;
            RotTrans(&v[3], &o3, &flag);
            p->x0 = pivotX + o0.x;
            p->y0 = pivotY + o0.y;
            p->x1 = pivotX + o1.x;
            p->y1 = pivotY + o1.y;
            p->x2 = pivotX + o2.x;
            p->y2 = pivotY + o2.y;
            p->x3 = pivotX + o3.x;
            p->y3 = pivotY + o3.y;
            du = -1;
            dv = -1;
        }
        p->u0 = texU;
        p->v0 = texV;
        p->u1 = texU + (width + du);
        p->v1 = texV;
        p->u2 = texU;
        p->v2 = texV + (height + dv);
        p->u3 = texU + (width + du);
        p->v3 = texV + (height + dv);
        p->clut = clutUsed;
        p->tpage = tpage;
        AddPrim(SCREEN->lists->layers, p);
    }
}
