/*
 * Drawing ribbons and ropes: strips of shaded quads between two rows of points.
 * They are lit by how near the middle of the screen they are, plus a slow pulse.
 */
#include "game.hh"
#include "screen.hh"

extern "C" {
extern u8 D_8009B3C8[16];                   /* a pulse of light */
void AddToDepthBucket(GameState *gs, void *p);
s16 CalculateVectorMagnitude(s16 x, s16 y);
}
/* A rough distance: half the sum of both sides, at most 512. */
static inline s16 RoughLength(s16 x, s16 y) {
    s16 n = (u32)((x < 0 ? -x : x) + (y < 0 ? -y : y)) >> 1;
    if (n > 0x200) n = 0x200;
    return n;
}

struct RibbonStrip : SpriteContext {
    PolyGT4 *quads[2]; s16 backX, backY;    /* 3C, 44 */
    Point *back; s32 p4C; Point *front; s16 count; u8 step, kind, plain; /* 48, 50, 54 */
    void DrawRibbon() asm("RenderRopeSegments");
};

void RibbonStrip::DrawRibbon() {
    if (!ownsVram) return;
    if (!visible) return;
    if (!width) return;
    if (!height) return;
    u8 u = texU;
    u8 phase = (g_pGameState->frame >> 3) & 0xF;
    u8 buffer = SCREEN->buffer;
    for (u16 i = 0; i < count - 1; i++) {
        PolyGT4 *p = &quads[buffer][i];
        SetPolyGT4(p);
        SetShadeTex(p, !shaded);
        SetSemiTrans(p, seeThrough || ghost);
        Point *far = &back[i];
        Point *near = &front[i];
        p->x0 = backX + far[0].x;
        p->y0 = backY + far[0].y;
        p->x1 = backX + far[1].x;
        p->y1 = backY + far[1].y;
        p->x2 = drawX + near[0].x;
        p->y2 = drawY + near[0].y;
        p->x3 = drawX + near[1].x;
        p->y3 = drawY + near[1].y;
        s32 du = i == count - 2 ? -1 : 0;
        p->u0 = u;
        p->v0 = texV;
        p->u1 = u + (step + du);
        p->v1 = texV;
        p->u2 = u;
        p->v2 = texV + (height - 1);
        p->u3 = u + (step + du);
        p->v3 = texV + (height - 1);
        p->clut = clutUsed;
        p->tpage = tpage;
        if (!plain) {
            p->r0 = r;
            p->g0 = g;
            p->b0 = b;
            p->r1 = r;
            p->g1 = g;
            p->b1 = b;
            p->r2 = r;
            p->g2 = g;
            p->b2 = b;
            p->r3 = r;
            p->g3 = g;
            p->b3 = b;
        } else if (kind) {
            s16 n = 0x40 - (RoughLength((s16)(0xA0 - ((backX + far[0].x + backX + far[1].x) >> 1)), (s16)(0x78 - ((backY + far[0].y + backY + far[1].y) >> 1))) >> 1);
            s16 v = n < 0 ? 0 : n;
            v += D_8009B3C8[phase];
            p->r0 = v;
            p->g0 = v;
            p->b0 = v;
            p->r1 = v;
            p->g1 = v;
            p->b1 = v;
            p->r2 = r;
            p->g2 = g;
            p->b2 = b;
            p->r3 = r;
            p->g3 = g;
            p->b3 = b;
        } else {
            s16 n = 0x40 - (RoughLength((s16)(0xA0 - ((drawX + near[0].x + drawX + near[1].x) >> 1)), (s16)(0x78 - ((drawY + near[0].y + drawY + near[1].y) >> 1))) >> 1);
            s16 v = n < 0 ? 0 : n;
            v += D_8009B3C8[phase];
            p->r0 = r;
            p->g0 = g;
            p->b0 = b;
            p->r1 = r;
            p->g1 = g;
            p->b1 = b;
            p->r2 = v;
            p->g2 = v;
            p->b2 = v;
            p->r3 = v;
            p->g3 = v;
            p->b3 = v;
        }
        ADD(p);
        phase = (phase + 1) & 0xF;
        u += step;
    }
}

struct RopeStrip : SpriteContext {
    PolyGT4 *quads[2]; s16 backX, backY;    /* 3C, 44 */
    u16 *lengths; Point *back; s32 p50; Point *front; s16 count; u8 step, kind, measure, lit; /* 48, 54, 58 */
    void DrawRope() asm("RenderPathEntitySegments");
};

void RopeStrip::DrawRope() {
    if (!ownsVram) return;
    if (!visible) return;
    if (!width) return;
    if (!height) return;
    u8 u = texU;
    u8 phase = (g_pGameState->frame >> 3) & 0xF;
    u8 buffer = SCREEN->buffer;
    for (u16 i = 0; i < count - 1; i++) {
        PolyGT4 *p = &quads[buffer][i];
        SetShadeTex(p, !shaded);
        SetSemiTrans(p, seeThrough || ghost);
        Point *far = &back[i];
        Point *near = &front[i];
        p->x0 = backX + far[0].x;
        p->y0 = backY + far[0].y;
        p->x1 = backX + far[1].x;
        p->y1 = backY + far[1].y;
        p->x2 = drawX + near[0].x;
        p->y2 = drawY + near[0].y;
        p->x3 = drawX + near[1].x;
        p->y3 = drawY + near[1].y;
        Point *next = far + 1;
        if (measure) {
            s16 x = 0xA0 - ((drawX + near[0].x + drawX + near[1].x) >> 1);
            s16 y = 0x78 - ((drawY + near[0].y + drawY + near[1].y) >> 1);
            if (x >= 0x200 || y >= 0x200 || x < -0x1FF || y < -0x1FF) lengths[i] = 0x200;
            else lengths[i] = CalculateVectorMagnitude(x, y);
        }
        p->pad2 = lengths[i];
        s32 du = i == count - 2 ? -1 : 0;
        p->u0 = u;
        p->v0 = texV;
        p->u1 = u + (step + du);
        p->v1 = texV;
        p->u2 = u;
        p->v2 = texV + (height - 1);
        p->u3 = u + (step + du);
        p->v3 = texV + (height - 1);
        p->clut = clutUsed;
        p->tpage = tpage;
        if (!lit) {
            p->r0 = r;
            p->g0 = g;
            p->b0 = b;
            p->r1 = r;
            p->g1 = g;
            p->b1 = b;
            p->r2 = r;
            p->g2 = g;
            p->b2 = b;
            p->r3 = r;
            p->g3 = g;
            p->b3 = b;
        } else if (kind) {
            s16 n = 0x40 - (RoughLength((s16)(0xA0 - ((backX + far[0].x + backX + next->x) >> 1)), (s16)(0x78 - ((backY + far[0].y + backY + next->y) >> 1))) >> 1);
            s16 v = n < 0 ? 0 : n;
            v += D_8009B3C8[phase];
            p->r0 = v;
            p->g0 = v;
            p->b0 = v;
            p->r1 = v;
            p->g1 = v;
            p->b1 = v;
            p->r2 = r;
            p->g2 = g;
            p->b2 = b;
            p->r3 = r;
            p->g3 = g;
            p->b3 = b;
        } else {
            s16 n = 0x40 - (p->pad2 >> 1);
            s16 v = n < 0 ? 0 : n;
            v += D_8009B3C8[phase];
            p->r0 = r;
            p->g0 = g;
            p->b0 = b;
            p->r1 = r;
            p->g1 = g;
            p->b1 = b;
            p->r2 = v;
            p->g2 = v;
            p->b2 = v;
            p->r3 = v;
            p->g3 = v;
            p->b3 = v;
        }
        AddToDepthBucket(g_pGameState, p);
        phase = (phase + 1) & 0xF;
        u += step;
    }
    measure = !measure;
}
