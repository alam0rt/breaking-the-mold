/* =============================================================================
 * CalculateChildEntityRenderPos.c  --  PC-port attached-child screen anchor
 * =============================================================================
 * Functional-C body for CalculateChildEntityRenderPos
 * (asm/nonmatchings/effects/CalculateChildEntityRenderPos.s, 0x35C).
 * Render callback for entities attached to a parent (+0x100): zeroes the own
 * scroll offset (+0x38/+0x3A), runs the normal render update, then writes the
 * parent's world position (+0x2C/+0x2E, run through the CHILD's
 * moveCallbackX/Y transform slots) minus the parallax-attenuated camera into
 * the prim's secondary anchor (+0x44/+0x46).
 *
 * ROM quirk kept on purpose: the Y scroll compares the parent's Y factor
 * (+0x34) against 1.0 but then multiplies the camera Y by the X factor
 * (+0x30) -- see the mult at 0x8003446C. Reproduced faithfully.
 *
 * The ROM's two +0x108 branches compile to byte-identical bodies, so the
 * branch is dropped here.
 * ========================================================================== */
#include "common.h"
#include "globals.h"

extern void UpdateEntityRender(void *entity);
extern s16 TransformXCoord(void *e, s16 val);
extern s16 TransformYCoord(void *e, s16 val);

void CalculateChildEntityRenderPos(void *entity) {
    u8 *e = (u8 *)entity;
    u8 *gs = (u8 *)g_pGameState;
    u8 *parent;
    u8 *prim;
    s32 fx, fy;
    u16 sx, sy, wx, wy;

    *(s16 *)(e + 0x38) = 0;
    *(s16 *)(e + 0x3A) = 0;
    UpdateEntityRender(e);

    parent = *(u8 **)(e + 0x100);
    fx = *(s32 *)(parent + 0x30);
    if (fx == 0x10000) {
        sx = *(u16 *)(gs + 0x44);
    } else {
        sx = (u16)((u32)(*(s16 *)(gs + 0x44) * fx) >> 16);
    }
    fy = *(s32 *)(parent + 0x34);
    if (fy == 0x10000) {
        sy = *(u16 *)(gs + 0x46);
    } else {
        /* ROM bug: multiplies by the X factor (+0x30), not +0x34. */
        sy = (u16)((u32)(*(s16 *)(gs + 0x46) * *(s32 *)(parent + 0x30)) >> 16);
    }

    wx = (u16)TransformXCoord(e, (s16)*(u16 *)(parent + 0x2C));
    wy = (u16)TransformYCoord(e, (s16)*(u16 *)(parent + 0x2E));
    prim = *(u8 **)(e + 0x34);
    *(s16 *)(prim + 0x44) = (s16)(wx - sx);
    *(s16 *)(prim + 0x46) = (s16)(wy - sy);
}
