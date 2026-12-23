/*
 * Two effects drawn straight into the frame: a turning picture and a searchlight.
 *
 * @const RenderRotatedTexturedQuad D_800108B0
 */
#include "game.hh"
#include "screen.hh"


/* The last frame shown, turned about the middle of the screen. */
struct TurnedFrame : Drawable {
    u8 colour[3], shade; u16 turn; u8 dx, dy, w, h; /* 10 .. 19 */
    void DrawFrame() asm("RenderRotatedTexturedQuad");
};
void TurnedFrame::DrawFrame() {
    PolyFT4 *p = AllocPrim40(g_pBlbHeapBase);
    SetPolyFT4(p);
    p->r0 = shade + colour[0];
    p->g0 = shade + colour[1];
    p->b0 = shade + colour[2];
    SetShadeTex(p, 0);
    SetSemiTrans(p, 0);
    s16 wide = w;
    s16 high = h;
    Matrix m = { { { 0x1000, 0, 0 }, { 0, 0x1000, 0 }, { 0, 0, 0x1000 } }, { 0, 0, 0 } };
    SetTransMatrix(&m);
    RotMatrixZ(turn, &m);
    SetRotMatrix(&m);
    ShortVector v[4];
    v[0].x = drawX - 0x78;
    v[0].y = drawY - 0x78;
    v[0].z = 0;
    v[1].x = drawX + wide - 0x78;
    v[1].y = drawY - 0x78;
    v[1].z = 0;
    v[2].x = drawX - 0x78;
    v[2].y = drawY + high - 0x78;
    v[2].z = 0;
    v[3].x = drawX + wide - 0x78;
    v[3].y = drawY + high - 0x78;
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
    s16 x0_ = o0.x + 0x78;
    p->x0 = dx + x0_;
    s16 y0_ = o0.y + 0x78;
    p->y0 = dy + y0_;
    s16 x1_ = o1.x + 0x78;
    p->x1 = dx + x1_;
    s16 y1_ = o1.y + 0x78;
    p->y1 = dy + y1_;
    s16 x2_ = o2.x + 0x78;
    p->x2 = dx + x2_;
    s16 y2_ = o2.y + 0x78;
    p->y2 = dy + y2_;
    s16 x3_ = o3.x + 0x78;
    p->x3 = dx + x3_;
    s16 y3_ = o3.y + 0x78;
    p->y3 = dy + y3_;
    s32 other = SCREEN->buffer == 0;
    p->u0 = 0;
    p->v0 = 0;
    p->u1 = 255;
    p->v1 = 0;
    p->u2 = 0;
    p->v2 = SCREEN->h - 1;
    p->u3 = 255;
    p->v3 = SCREEN->h - 1;
    p->clut = 0;
    p->tpage = GetTPage(2, 0, 0, other << 8);
    ADD(p);
}

struct Beam : Drawable {
    PolyG3 halves[2][2]; DrMode mode[2]; s16 angle; /* 10, 80, 90 */
    void DrawBeam() asm("RenderSpotlightBeamEffect");
};
void Beam::DrawBeam() {
    if (visible) {
        u8 buffer = SCREEN->buffer;
        PolyG3 *p = &halves[buffer][0];
        PolyG3 *q = &halves[buffer][1];
        SetPolyG3(p);
        SetPolyG3(q);
        s32 midY = drawY + (csin(angle) * 300 >> 12);
        s32 midX = drawX + (ccos(angle) * 300 >> 12);
        s32 leftY = drawY + (csin(angle - 0x60) * 300 >> 12);
        s32 leftX = drawX + (ccos(angle - 0x60) * 300 >> 12);
        s32 rightY = drawY + (csin(angle + 0x60) * 300 >> 12);
        s32 rightX = drawX + (ccos(angle + 0x60) * 300 >> 12);
        SetSemiTrans(p, 1);
        p->x0 = drawX;
        p->y0 = drawY;
        p->r0 = 0;
        p->g0 = 0;
        p->b0 = 0;
        p->r1 = 0;
        p->g1 = 0;
        p->b1 = 0;
        p->r2 = 255;
        p->g2 = 255;
        p->b2 = 255;
        p->x1 = leftX;
        p->y1 = leftY;
        p->x2 = midX;
        p->y2 = midY;
        ADD(p);
        SetSemiTrans(q, 1);
        q->x0 = drawX;
        q->y0 = drawY;
        q->r0 = 0;
        q->g0 = 0;
        q->b0 = 0;
        q->r1 = 0;
        q->g1 = 0;
        q->b1 = 0;
        q->r2 = 255;
        q->g2 = 255;
        q->b2 = 255;
        q->x1 = rightX;
        q->y1 = rightY;
        q->x2 = midX;
        q->y2 = midY;
        ADD(q);
        DrMode *m = &mode[buffer];
        SetDrawTPage(m, 0, 0, (u16)GetTPage(0, 1, 0, 0));
        ADD(m);
    }
}
