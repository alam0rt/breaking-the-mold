/* =============================================================================
 * WarpedGrid_Draw.c  --  PC-port framebuffer-ripple grid effect
 * =============================================================================
 * Functional-C body for WarpedGrid_Draw
 * (asm/nonmatchings/effects/WarpedGrid_Draw.s, 0xA0C).
 * Per-frame render callback of the "heat ripple / wobble" effect (L4/L8/L17):
 *
 *  1. Emits a cols x rows grid of POLY_FT4s whose vertices are the entity
 *     screen position (+0x0/+0x2) offset by the per-vertex distortion table
 *     (+0x3C, 2 x s16 per vertex, row stride cols+1, first cell at index 2),
 *     sampling the scratch texture via tpage +0x24 / clut +0x26.
 *  2. Appends the capture pass that runs FIRST in the OT walk (AddPrim is
 *     LIFO): open the draw area to full VRAM, black-fill the scratch rect
 *     (+0x10/+0x12 size +0x14/+0x16) with a TILE, then SPRT-copy the clamped
 *     framebuffer region under the effect (+0x0/+0x2 size +0x4/+0x6) into the
 *     scratch, and finally restore the framebuffer draw area/offset for the
 *     grid pass. gpu_gl.c executes the capture pass in software against the
 *     VRAM shadow (see area_targets_vram / vram_grab_framebuffer).
 *
 * PSX biases framebuffer Y by frameIdx*0x100 (double buffering); the port
 * renders one logical framebuffer, so the bias is dropped -- same convention
 * as tilemap_scroll.c. The per-buffer packet slots inside the entity
 * (+0x44..+0xFC strides) are kept exactly as the ROM lays them out.
 * ========================================================================== */
#include "common.h"
#include "view.h"
#include "globals.h"

extern void SetPolyFT4(void *p);
extern void SetShadeTex(void *p, int tge);
extern void SetSemiTrans(void *p, int abe);
extern void SetSprt(void *p);
extern void SetTile(void *p);
extern void SetDrawOffset(void *p, u16 *ofs);
extern void SetDrawArea(void *p, u16 *rect);
extern void *SetDrawTPage(void *p, int dfe, int dtd, int tpage);
extern long GetTPage(int tp, int abr, int x, int y);
extern void AddPrim(void *ot, void *prim);

void WarpedGrid_Draw(void *arg0) {
    u8 *e = (u8 *)arg0;
    u8 *base = (u8 *)g_pScreen;
    void *ot = *(u32 **)(*(u8 **)(base + 0xA084) + 0x70);
    u32 buf = *(u8 *)(base + 0xA088);
    s32 w, h, cols, rows, count, cellW, cellH, i;
    s32 scrW, scrH, x, y, cw, ch, dstX, dstY;
    s16 *vtab;
    u16 ofs[2], rect[4];

    if (e[0x2E] == 0 || *(s16 *)(e + 0xA) == 0) {
        return;
    }
    w = *(s16 *)(e + 0x4);
    h = *(s16 *)(e + 0x6);
    if (w == 0 || h == 0) {
        return;
    }

    cols = *(u8 *)(e + 0x104);
    rows = *(u8 *)(e + 0x105);
    count = *(u8 *)(e + 0x106);
    cellW = (w - 1) / cols;
    cellH = (h - 1) / rows;
    vtab = *(s16 **)(e + 0x3C);

    /* -- distorted grid (drawn LAST in the OT walk) -- */
    for (i = 0; i < count; i++) {
        u8 *q = *(u8 **)(e + 0xFC + buf * 4) + i * 0x28;
        s32 vi = ((i * (cols + 1)) / cols + 2) & 0xFF;
        s32 u0 = e[0x30] + (cellW & 0xFF) * (i % cols);
        s32 v0 = e[0x31] + (cellH & 0xFF) * (i / cols);
        SetPolyFT4(q);
        q[4] = e[0x34];
        q[5] = e[0x35];
        q[6] = e[0x36];
        SetShadeTex(q, e[0x33] == 0);
        SetSemiTrans(q, e[0x37] != 0 || e[0x38] != 0);
        *(s16 *)(q + 0x8)  = *(s16 *)(e + 0x0) + vtab[vi * 2];
        *(s16 *)(q + 0xA)  = *(s16 *)(e + 0x2) + vtab[vi * 2 + 1];
        *(s16 *)(q + 0x10) = *(s16 *)(e + 0x0) + vtab[(vi + 1) * 2];
        *(s16 *)(q + 0x12) = *(s16 *)(e + 0x2) + vtab[(vi + 1) * 2 + 1];
        *(s16 *)(q + 0x18) = *(s16 *)(e + 0x0) + vtab[(vi + cols + 1) * 2];
        *(s16 *)(q + 0x1A) = *(s16 *)(e + 0x2) + vtab[(vi + cols + 1) * 2 + 1];
        *(s16 *)(q + 0x20) = *(s16 *)(e + 0x0) + vtab[(vi + cols + 2) * 2];
        *(s16 *)(q + 0x22) = *(s16 *)(e + 0x2) + vtab[(vi + cols + 2) * 2 + 1];
        q[0xC]  = (u8)u0;
        q[0xD]  = (u8)v0;
        q[0x14] = (u8)(u0 + cellW);
        q[0x15] = (u8)v0;
        q[0x1C] = (u8)u0;
        q[0x1D] = (u8)(v0 + cellH);
        q[0x24] = (u8)(u0 + cellW);
        q[0x25] = (u8)(v0 + cellH);
        *(u16 *)(q + 0xE)  = *(u16 *)(e + 0x26);   /* clut */
        *(u16 *)(q + 0x16) = *(u16 *)(e + 0x24);   /* tpage */
        AddPrim(ot, q);
    }

    /* -- clamp the source framebuffer region to the screen -- */
    scrW = *(s16 *)(base + 0x0);
    scrH = *(s16 *)(base + 0x2);
    x = *(s16 *)(e + 0x0);
    y = *(s16 *)(e + 0x2);
    cw = *(u16 *)(e + 0x4);
    ch = *(u16 *)(e + 0x6);
    dstX = *(u16 *)(e + 0x10);
    dstY = *(u16 *)(e + 0x12);
    /* From here on they count from the top left corner that is shown. */
    x += g_viewMargin;
    y += g_viewMarginY;
    if (x < 0) {
        cw += x;
        dstX -= x;
        x = 0;
    }
    if (scrW + 2 * g_viewMargin < x + cw) {
        cw = scrW + 2 * g_viewMargin - x;
    }
    if (y < 0) {
        ch += y;
        dstY -= y;
        y = 0;
    }
    if (scrH + 2 * g_viewMarginY < y + ch) {
        ch = scrH + 2 * g_viewMarginY - y;
    }

    /* -- grid-pass draw state: origin + framebuffer clip -- */
    ofs[0] = 0;
    ofs[1] = 0;   /* PSX: buf * 0x100 fb-half bias */
    SetDrawOffset(e + buf * 0xC + 0x8C, ofs);
    AddPrim(ot, e + buf * 0xC + 0x8C);
    rect[0] = 0;
    rect[1] = 0;  /* PSX: buf * 0x100 */
    rect[2] = (u16)scrW;
    rect[3] = (u16)scrH;
    SetDrawArea(e + buf * 0xC + 0x5C, rect);
    AddPrim(ot, e + buf * 0xC + 0x5C);

    /* -- capture SPRT: framebuffer region -> scratch -- */
    if (cw > 0 && ch > 0) {
        u8 *spr = e + buf * 0x14 + 0xB4;
        u8 *tp = e + buf * 8 + 0xA4;
        SetSprt(spr);
        spr[4] = 0xFF;
        spr[5] = 0xFF;
        spr[6] = 0xFF;
        SetShadeTex(spr, 1);
        SetSemiTrans(spr, 0);
        spr[0xC] = (u8)(x & 0x3F);
        spr[0xD] = (u8)y;                /* PSX: (y + buf * 0x100) & 0xFF */
        *(s16 *)(spr + 0x8)  = (s16)dstX;
        *(s16 *)(spr + 0xA)  = (s16)dstY;
        *(s16 *)(spr + 0x10) = (s16)cw;
        *(s16 *)(spr + 0x12) = (s16)ch;
        *(u16 *)(spr + 0xE)  = 0;
        port_gpu_note_source(spr, x, y);
        AddPrim(ot, spr);
        SetDrawTPage(tp, 0, 0,
                     (int)(GetTPage(2, 0, x & ~0x3F, y & ~0xFF) & 0xFFFF));
        AddPrim(ot, tp);
    }

    /* -- black-clear the whole scratch rect (runs before the SPRT copy) -- */
    {
        u8 *tile = e + buf * 0x10 + 0xDC;
        SetTile(tile);
        tile[4] = 0;
        tile[5] = 0;
        tile[6] = 0;
        *(s16 *)(tile + 0x8) = *(s16 *)(e + 0x10);
        *(s16 *)(tile + 0xA) = *(s16 *)(e + 0x12);
        *(s16 *)(tile + 0xC) = *(s16 *)(e + 0x14);
        *(s16 *)(tile + 0xE) = *(s16 *)(e + 0x16);
        AddPrim(ot, tile);
    }

    /* -- capture-pass draw state: zero origin + full-VRAM clip (runs FIRST) -- */
    ofs[0] = 0;
    ofs[1] = 0;
    SetDrawOffset(e + buf * 0xC + 0x74, ofs);
    AddPrim(ot, e + buf * 0xC + 0x74);
    rect[0] = 0;
    rect[1] = 0;
    rect[2] = 0x400;
    rect[3] = 0x200;
    SetDrawArea(e + buf * 0xC + 0x44, rect);
    AddPrim(ot, e + buf * 0xC + 0x44);
}
