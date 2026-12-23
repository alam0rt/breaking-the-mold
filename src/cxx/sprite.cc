/*
 * @symbol _vt.8Drawable       D_8001039C
 * @symbol _vt.13SpriteContext D_80010384
 * @symbol __13SpriteContexts  InitSpriteContextDefaults
 * @symbol _._13SpriteContext  FreeTextureResource
 * @symbol __13SpriteContextsssUc PrepareSpriteVRAMSlotForContext
 * @const RenderSpriteOrScaledQuad D_80010324
 */
#include "game.hh"
#include "screen.hh"



SpriteContext::~SpriteContext() {
    if (ownsAny) {
        if (ownsVram) FreeVRAMSlot(g_pBlbHeapBase, vram);
        if (clutUsed) FreeCLUTSlot(g_pBlbHeapBase, &clut);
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
    if (depth != 2 && AllocateCLUTSlot(g_pBlbHeapBase, &clut, depth)) clutUsed = GetClut(clut.x, clut.y);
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
        s->r0 = r;
        s->g0 = g;
        s->b0 = b;
        SetShadeTex(s, !shaded);
        SetSemiTrans(s, seeThrough || ghost);
        s->w = width;
        s->h = height;
        s->x0 = drawX;
        s->y0 = drawY;
        s->u0 = texU;
        s->v0 = texV;
        s->clut = clutUsed;
        ADD(s);
        DrMode *m = AllocPrim8(g_pBlbHeapBase);
        SetDrawTPage(m, 0, 0, tpage);
        ADD(m);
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
        p->r0 = r;
        p->g0 = g;
        p->b0 = b;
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
        ADD(p);
    }
}
