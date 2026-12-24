/* =============================================================================
 * MidGrid_Draw.c  --  PC-port tilemap layer render callback
 * =============================================================================
 * Faithful transcription of export/SLES_010.90.c MidGrid_Draw
 * (0x8001xxxx, INCLUDE_ASM in src/sprite.c). The render callback (vtable +0xC) of
 * a bounded 16x16 tilemap layer: off-screen culls the layer against the camera,
 * then links its pre-built SPRT_16 primitive chain into the ordering table,
 * bracketed by two DR_OFFSET packets that shift the whole layer for scrolling.
 *
 * The SPRT_16 chain + the two DR_OFFSET slots live inside the layer struct
 * (param_1), pre-allocated/pre-filled by MidGrid_ctor at level load.
 * The active frame buffer index is g_pScreen+0xA088 (uVar1); the GPU
 * context ptr is g_pScreen+0xA084 and its OT head is at +0x70.
 *
 * param_1 is u_short* -> param_1[N] is the short at byte N*2; primitive slots
 * are addressed as `param_1 + wordIndex` (short-pointer arithmetic).
 * Layer fields: screenX@param_1[0], screenY@param_1[1], noBoundsX@byte+0x6c
 * (param_1[0x36] lo), noBoundsY@byte+0x6d, tileX@[0x30], tileY@[0x31],
 * spanW@[0x32], spanH@[0x33].
 * ---------------------------------------------------------------------------*/
#include "common.h"
#include "view.h"
#include "globals.h"
#include <stdint.h>

extern void *g_pScreen;
extern void  SetDrawOffset(void *p, u16 *ofs);
extern void  AddPrim(void *ot, void *prim);
extern void  AddPrims(void *ot, void *head, void *tail);

void MidGrid_Draw(u16 *param_1) {
    u8  *heap = (u8 *)g_pScreen;
    u32  uVar1;
    /* One array, NOT two adjacent locals. SetDrawOffset reads ofs[0] and
     * ofs[1], and m2c's split `u16 local_28; s16 local_26;` only works if the
     * compiler happens to place them contiguously in that order. It does not:
     * ofs[1] picked up an unrelated stack slot, so every packet this function
     * emitted had a correct x and a garbage y (-26624 in practice). That drew
     * all of level 2's 16x16 background layers ~26k pixels above the screen,
     * leaving the DRAWENV backdrop showing through as a blank background. */
    u16  ofs[2];
    void *ot;
    s32 margin = g_viewMargin, marginY = g_viewMarginY;

    /* ---- X-axis off-screen cull (unless noBoundsX) ---- */
    if ((char)param_1[0x36] == 0) {
        if ((s32)(s16)param_1[0x30] + (s32)(s16)param_1[0x32] <= -(s32)(s16)param_1[0] - margin >> 4) {
            return;
        }
        if (-(s32)(s16)param_1[0] + (s32)*(s16 *)heap + margin - 1 >> 4 < (s32)(s16)param_1[0x30]) {
            return;
        }
    }
    /* ---- Y-axis off-screen cull (unless noBoundsY) ---- */
    if (*(char *)((u8 *)param_1 + 0x6d) == 0) {
        if ((s32)(s16)param_1[0x31] + (s32)(s16)param_1[0x33] <= -(s32)(s16)param_1[1] - marginY >> 4) {
            return;
        }
        if (-(s32)(s16)param_1[1] + (s32)*(s16 *)(heap + 2) + marginY - 1 >> 4 < (s32)(s16)param_1[0x31]) {
            return;
        }
    }

    uVar1 = (u32)*(u8 *)(heap + 0xA088);          /* active buffer index */
    ot = *(void **)(*(s32 *)(heap + 0xA084) + 0x70);

    /* ---- pre-scroll DR_OFFSET + the tilemap SPRT_16 chain ----
     * PC: SetDrawOffset takes a RAW signed pixel offset (gpu_gl.c's quad_tex_ex
     * adds it straight to vertex coords). The PSX packet encoding -- the
     * +0x8000 sign bias and the +buf*0x100 framebuffer-half bias below -- is a
     * hardware artifact the single-texture PC backend must NOT apply, or a
     * negative scroll wraps to a huge positive offset and the whole 16x16 layer
     * draws off screen. Use the raw scroll, matching BigGrid_Queue. */
    ofs[0] = 0;
    ofs[1] = 0;
    SetDrawOffset(param_1 + uVar1 * 6 + 0x10, ofs);
    AddPrim(ot, param_1 + uVar1 * 6 + 0x10);
    AddPrims(ot, *(void **)(param_1 + uVar1 * 2 + 0x28),
                 *(void **)(param_1 + uVar1 * 2 + 0x2c));

    /* ---- post-scroll DR_OFFSET: raw layer scroll (worldX, worldY) ---- */
    ofs[0] = param_1[0];
    ofs[1] = param_1[1];
    SetDrawOffset(param_1 + uVar1 * 6 + 0x1c, ofs);
    AddPrim(ot, param_1 + uVar1 * 6 + 0x1c);
    port_view_repeat(param_1);
}
