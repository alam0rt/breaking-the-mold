/*
 * A turning star of eight points.
 */
#include "game.hh"
#include "screen.hh"

extern "C" {
s32 csin(s32 angle);
s32 ccos(s32 angle);
}

struct Star : Drawable {
    PolyG3 points[2][8]; DrMode mode[2];    /* 010, 1D0 */
    u8 size, innerW, innerH, outerW, outerH, dropY, seed, moving; /* 1E0 */
    void DrawStar() asm("Render_RotatingStarEffect");
};

void Star::DrawStar() {
    if (visible) {
        u8 buffer = SCREEN->buffer;
        if (moving) seed = g_pGameState->frame;
        u16 angle = seed << 5;
        u8 glow = seed;
        if (glow >= 0x80) glow = -glow;
        for (u8 i = 0; i < 4; i++) {
            PolyG3 *p = &points[buffer][i];
            PolyG3 *q = &points[buffer][i + 4];
            SetPolyG3(p);
            SetPolyG3(q);
            u16 a = angle + 0x100;
            s32 d = ccos(a) * outerW * size >> 13;
            s32 tipX = drawX + d;
            s32 farX = drawX - d;
            s32 tipY = drawY + (csin(a) * outerH * size >> 13) + dropY;
            s32 farY = drawY + (csin(a + 0x800) * outerH * size >> 13) + dropY;
            a = angle + 0x80;
            d = ccos(a) * innerW * size >> 13;
            s32 leftX = drawX + d;
            s32 farLeftX = drawX - d;
            d = csin(a) * innerH * size >> 13;
            s32 leftY = drawY + d;
            s32 farLeftY = drawY - d;
            a = angle + 0x180;
            d = ccos(a) * innerW * size >> 13;
            s32 rightX = drawX + d;
            s32 farRightX = drawX - d;
            d = csin(a) * innerH * size >> 13;
            s32 rightY = drawY + d;
            s32 farRightY = drawY - d;
            SetSemiTrans(p, 1);
            p->r0 = glow;
            p->g0 = 0x60;
            p->b0 = 0x10;
            p->r1 = 0;
            p->g1 = 0;
            p->b1 = 0;
            p->r2 = 0;
            p->g2 = 0;
            p->b2 = 0;
            p->x0 = tipX;
            p->y0 = tipY;
            p->x1 = leftX;
            p->y1 = leftY;
            p->x2 = rightX;
            p->y2 = rightY;
            ADD(p);
            SetSemiTrans(q, 1);
            q->r0 = glow;
            q->g0 = 0x60;
            q->b0 = 0x10;
            q->r1 = 0;
            q->g1 = 0;
            q->b1 = 0;
            q->r2 = 0;
            q->g2 = 0;
            q->b2 = 0;
            q->x0 = farX;
            q->y0 = farY;
            q->x1 = farLeftX;
            q->y1 = farLeftY;
            q->x2 = farRightX;
            q->y2 = farRightY;
            angle += 0x200;
            ADD(q);
        }
        DrMode *m = &mode[buffer];
        SetDrawTPage(m, 0, 0, (u16)GetTPage(0, 1, 0, 0));
        ADD(m);
        if (moving && size > 2) size--;
    }
    moving = 0;
}
