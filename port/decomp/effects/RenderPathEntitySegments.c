/* =============================================================================
 * RenderPathEntitySegments.c  --  PC-port segmented path/rope renderer
 * =============================================================================
 * Functional-C body for RenderPathEntitySegments
 * (asm/nonmatchings/effects/RenderPathEntitySegments.s, 0x5B8).
 * Per-frame render of a ribbon of POLY_GT4 segments (0x34 bytes each,
 * double-buffered array at +0x3C/+0x40) strung between a top vertex chain
 * (+0x4C, s16 pairs, offset by +0x44/+0x46) and a bottom chain (+0x54,
 * offset by +0x0/+0x2). Every other frame (+0x5C toggle) the per-segment
 * camera distance table (+0x48, u16) is refreshed via
 * CalculateVectorMagnitude against screen centre (0xA0,0x78), clamped to
 * 0x200; the value rides in the GT4's pad word (+0x26) as the depth-bucket
 * sort key. UV ribbons step +0x5A per segment from base (+0x30/+0x31) with
 * the texture clut/tpage at +0x26/+0x24. Colour modes: +0x5D == 0 flat
 * (+0x34..+0x36); else +0x5B != 0 shimmer-brightens the TOP edge by camera
 * distance, else the BOTTOM edge by the stored depth -- both add the
 * 16-entry pulse table D_8009B3C8 phased from the frame counter
 * (gs +0x10C >> 3). Segments go to AddToDepthBucket, not the plain OT.
 * ========================================================================== */
#include "common.h"
#include "globals.h"

extern void SetShadeTex(void *p, int tge);
extern void SetSemiTrans(void *p, int abe);
extern s32 CalculateVectorMagnitude(s16 x, s16 y);
extern void AddToDepthBucket(void *gs, void *node);
extern u8 D_8009B3C8[16];

void RenderPathEntitySegments(void *entity) {
    u8 *e = (u8 *)entity;
    u8 *gs = (u8 *)g_pGameState;
    u8 *base = (u8 *)g_pBlbHeapBase;
    u32 buf;
    u32 phase;
    s32 i, count;
    u8 u;

    if (e[0x2E] == 0 || *(s16 *)(e + 0xA) == 0 || *(s16 *)(e + 0x4) == 0 ||
        *(s16 *)(e + 0x6) == 0) {
        return;
    }
    buf = *(u8 *)(base + 0xA088);
    phase = (*(u32 *)(gs + 0x10C) >> 3) & 0xF;
    u = e[0x30];
    count = *(s16 *)(e + 0x58);

    for (i = 0; i < count - 1; i++) {
        u8 *q = *(u8 **)(e + 0x3C + buf * 4) + i * 0x34;
        s16 *top = (s16 *)(*(u8 **)(e + 0x4C) + i * 4);
        s16 *bot = (s16 *)(*(u8 **)(e + 0x54) + i * 4);
        u16 *depth = (u16 *)(*(u8 **)(e + 0x48) + i * 2);
        s32 lastAdj = (i == count - 2) ? -1 : 0;
        s32 uEnd = u + *(s16 *)(e + 0x5A) + lastAdj;
        s32 vEnd = e[0x31] + (u8)*(s16 *)(e + 0x6) - 1;

        SetShadeTex(q, e[0x33] == 0);
        SetSemiTrans(q, e[0x37] != 0 || e[0x38] != 0);
        *(s16 *)(q + 0x8)  = *(s16 *)(e + 0x44) + top[0];
        *(s16 *)(q + 0xA)  = *(s16 *)(e + 0x46) + top[1];
        *(s16 *)(q + 0x14) = *(s16 *)(e + 0x44) + top[2];
        *(s16 *)(q + 0x16) = *(s16 *)(e + 0x46) + top[3];
        *(s16 *)(q + 0x20) = *(s16 *)(e + 0x0) + bot[0];
        *(s16 *)(q + 0x22) = *(s16 *)(e + 0x2) + bot[1];
        *(s16 *)(q + 0x2C) = *(s16 *)(e + 0x0) + bot[2];
        *(s16 *)(q + 0x2E) = *(s16 *)(e + 0x2) + bot[3];

        if (e[0x5C] != 0) {
            s16 ex = *(s16 *)(e + 0x0);
            s16 ey = *(s16 *)(e + 0x2);
            s16 dx = (s16)(0xA0 - ((ex + bot[0] + ex + bot[2]) >> 1));
            s16 dy = (s16)(0x78 - ((ey + bot[1] + ey + bot[3]) >> 1));
            if (dx < 0x200 && dx >= -0x1FF && dy < 0x200 && dy >= -0x1FF) {
                *depth = (u16)CalculateVectorMagnitude(dx, dy);
            } else {
                *depth = 0x200;
            }
        }
        *(u16 *)(q + 0x26) = *depth;   /* depth-bucket sort key (GT4 pad) */

        q[0xC]  = u;
        q[0xD]  = e[0x31];
        q[0x18] = (u8)uEnd;
        q[0x19] = e[0x31];
        q[0x24] = u;
        q[0x25] = (u8)vEnd;
        q[0x30] = (u8)uEnd;
        q[0x31] = (u8)vEnd;
        *(u16 *)(q + 0xE)  = *(u16 *)(e + 0x26);   /* clut */
        *(u16 *)(q + 0x1A) = *(u16 *)(e + 0x24);   /* tpage */

        if (e[0x5D] == 0) {
            q[0x4] = e[0x34]; q[0x5] = e[0x35]; q[0x6] = e[0x36];
            q[0x10] = e[0x34]; q[0x11] = e[0x35]; q[0x12] = e[0x36];
            q[0x1C] = e[0x34]; q[0x1D] = e[0x35]; q[0x1E] = e[0x36];
            q[0x28] = e[0x34]; q[0x29] = e[0x35]; q[0x2A] = e[0x36];
        } else if (e[0x5B] != 0) {
            /* top edge shimmers by camera distance */
            s16 ex = *(s16 *)(e + 0x44);
            s16 ey = *(s16 *)(e + 0x46);
            s16 dx = (s16)(0xA0 - ((ex + top[0] + ex + top[2]) >> 1));
            s16 dy = (s16)(0x78 - ((ey + top[1] + ey + top[3]) >> 1));
            u32 m = (u32)((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy)) >> 1;
            s32 v;
            u8 c;
            if ((s16)m >= 0x201) {
                m = 0x200;
            }
            v = 0x40 - ((s32)(m << 16) >> 17);
            if (v < 0) {
                v = 0;
            }
            c = (u8)(v + D_8009B3C8[phase]);
            q[0x4] = c; q[0x5] = c; q[0x6] = c;
            q[0x10] = c; q[0x11] = c; q[0x12] = c;
            q[0x1C] = e[0x34]; q[0x1D] = e[0x35]; q[0x1E] = e[0x36];
            q[0x28] = e[0x34]; q[0x29] = e[0x35]; q[0x2A] = e[0x36];
        } else {
            /* bottom edge shimmers by the stored depth */
            s32 v = 0x40 - (*(u16 *)(q + 0x26) >> 1);
            u8 c;
            if (v & 0x8000) {
                v = 0;
            }
            c = (u8)(v + D_8009B3C8[phase]);
            q[0x4] = e[0x34]; q[0x5] = e[0x35]; q[0x6] = e[0x36];
            q[0x10] = e[0x34]; q[0x11] = e[0x35]; q[0x12] = e[0x36];
            q[0x1C] = c; q[0x1D] = c; q[0x1E] = c;
            q[0x28] = c; q[0x29] = c; q[0x2A] = c;
        }

        AddToDepthBucket(g_pGameState, q);
        phase = (phase + 1) & 0xF;
        u = (u8)(u + *(s16 *)(e + 0x5A));
    }
    e[0x5C] = (e[0x5C] == 0);
}
