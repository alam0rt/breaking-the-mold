/*
 * An expanding ring seen at an angle: eight spokes, each a glowing pair of
 * triangles, that grows a little every frame.
 */
#include "game.hh"
#include "screen.hh"

extern "C" {
s32 csin(s32 angle);
s32 ccos(s32 angle);
}

struct Ripple : Drawable {
    PolyG3 spokes[2][16]; DrMode mode[2];   /* 010, 390 */
    s16 radius, speed, growth; u8 seed, moving; /* 3A0, 3A6 */
    void DrawRipple() asm("RenderRippleExpandEffect");
};

void Ripple::DrawRipple() {
    u16 angle = 0x100;
    u8 buffer;
    if (visible) {
        u8 glow = (seed & 7) << 4;
        buffer = SCREEN->buffer;
        if (moving) seed = g_pGameState->frame;
        s16 above = 0x78 - drawY;
        if (above < 0) above = -above;
        if (above < 8) above = 8;
        s16 tall = radius * above / 480;
        Point inner[8], outer[8];
        for (u8 i = 0; i < 4; i++) {
            u16 a = angle;
            s32 dx = ccos(a) * radius >> 12;
            outer[i].x = drawX + dx;
            outer[i + 4].x = drawX - dx;
            outer[i].y = drawY + (csin(a) * tall >> 12);
            outer[i + 4].y = drawY + (csin(a + 0x800) * tall >> 12);
            a = angle + 0x100;
            dx = ccos(a) * radius >> 13;
            inner[i].x = drawX + dx;
            inner[i + 4].x = drawX - dx;
            inner[i].y = drawY + (csin(a) * tall >> 13);
            inner[i + 4].y = drawY + (csin(a + 0x800) * tall >> 13);
            angle += 0x200;
        }
        for (u8 i = 0; i < 8; i++) {
            PolyG3 *p = &spokes[buffer][i];
            PolyG3 *q = &spokes[buffer][i + 8];
            SetPolyG3(p);
            SetPolyG3(q);
            SetSemiTrans(p, 1);
            p->x0 = inner[(i - 1) & 7].x;
            p->y0 = inner[(i - 1) & 7].y;
            p->x1 = outer[i].x;
            p->y1 = outer[i].y;
            p->x2 = inner[i].x;
            p->y2 = inner[i].y;
            p->r0 = 0x40;
            p->g0 = 0;
            p->b0 = 0;
            p->r1 = 0x80;
            p->g1 = 0x80;
            p->b1 = 0;
            p->r2 = 0x40;
            p->g2 = 0;
            p->b2 = 0;
            ADD(p);
            SetSemiTrans(q, 1);
            q->x0 = outer[i].x;
            q->y0 = outer[i].y;
            q->x1 = outer[(i + 1) & 7].x;
            q->y1 = outer[(i + 1) & 7].y;
            q->x2 = inner[i].x;
            q->y2 = inner[i].y;
            q->r0 = 0;
            q->g0 = 0;
            q->b0 = 0;
            q->r1 = 0;
            q->g1 = 0;
            q->b1 = 0;
            q->r2 = glow + 0x60;
            q->g2 = 0x40;
            q->b2 = 0x30;
            ADD(q);
        }
        DrMode *m = &mode[buffer];
        SetDrawTPage(m, 0, 0, (u16)GetTPage(0, 1, 0, 0));
        ADD(m);
    }
    if (moving) {
        moving = 0;
        radius += speed;
        speed += growth;
    }
}
