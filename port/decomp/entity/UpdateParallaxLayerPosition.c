/* =============================================================================
 * UpdateParallaxLayerPosition.c  --  PC-port parallax layer screen placement
 * =============================================================================
 * Functional-C body for UpdateParallaxLayerPosition
 * (asm/nonmatchings/entity/UpdateParallaxLayerPosition.s, 0x830).
 * Per-frame: projects a parallax layer entity's world position (+0x68/+0x6A,
 * run through the moveCallbackX/Y FSM transform slots) into screen space and
 * writes the sprite prim (+0x34): screen XY (+0x0/+0x2), 16.16 scale factors
 * (+0x1C/+0x20), and the optional secondary anchor (+0x2A/+0x2C) gated by
 * +0x72. Camera scroll (gs +0x44/+0x46) is attenuated by the per-axis 16.16
 * parallax factors (+0x60/+0x64); +0x74/+0x75 are the per-axis mirror flags
 * which flip the +0x38..+0x3E offset/extent handling (mirrored placement gets
 * the classic "+1" right/bottom-edge correction). The ROM inlines the
 * TransformXCoord/TransformYCoord slot dispatch; the port calls the matched
 * src/anim.c helpers (identical semantics).
 * ========================================================================== */
#include "common.h"
#include "globals.h"

extern s16 TransformXCoord(void *e, s16 val);
extern s16 TransformYCoord(void *e, s16 val);

void UpdateParallaxLayerPosition(void *entity) {
    u8 *e = (u8 *)entity;
    u8 *gs = (u8 *)g_pGameState;
    u8 *prim = *(u8 **)(e + 0x34);
    s32 fx, fy, scaleX, scaleY;
    u16 scrollX, scrollY;
    s16 offX, extX, offY, extY;
    s32 wx, wy, px, py;

    if (prim == NULL) {
        return;
    }

    fx = *(s32 *)(e + 0x60);
    if (fx == 0x10000) {
        scrollX = *(u16 *)(gs + 0x44);
    } else {
        scrollX = (u16)((u32)(*(s16 *)(gs + 0x44) * fx) >> 16);
    }
    fy = *(s32 *)(e + 0x64);
    if (fy == 0x10000) {
        scrollY = *(u16 *)(gs + 0x46);
    } else {
        scrollY = (u16)((u32)(*(s16 *)(gs + 0x46) * fy) >> 16);
    }

    scaleX = *(s32 *)(e + 0x50);
    scaleY = *(s32 *)(e + 0x54);
    offX = *(s16 *)(e + 0x38);
    offY = *(s16 *)(e + 0x3A);
    extX = *(s16 *)(e + 0x3C);
    extY = *(s16 *)(e + 0x3E);

    wx = (u16)TransformXCoord(e, (s16)*(u16 *)(e + 0x68));
    if (scaleX == 0x10000) {
        if (e[0x74] != 0) {
            px = ((wx - scrollX) - extX) - offX + 1;
        } else {
            px = offX + (wx - scrollX);
        }
    } else if (e[0x74] != 0) {
        px = ((wx - scrollX) - ((extX * scaleX) >> 16)) -
             ((offX * scaleX) >> 16) + 1;
    } else {
        px = (wx - scrollX) + ((offX * scaleX) >> 16);
    }
    *(s16 *)(prim + 0x0) = (s16)px;

    wy = (u16)TransformYCoord(e, (s16)*(u16 *)(e + 0x6A));
    if (scaleY == 0x10000) {
        if (e[0x75] != 0) {
            py = ((wy - scrollY) - extY) - offY + 1;
        } else {
            py = offY + (wy - scrollY);
        }
    } else if (e[0x75] != 0) {
        py = ((wy - scrollY) - ((extY * scaleY) >> 16)) -
             ((offY * scaleY) >> 16) + 1;
    } else {
        py = (wy - scrollY) + ((offY * scaleY) >> 16);
    }
    *(s16 *)(prim + 0x2) = (s16)py;

    *(s32 *)(prim + 0x1C) = scaleX;
    *(s32 *)(prim + 0x20) = scaleY;
    *(u16 *)(prim + 0x28) = *(u16 *)(e + 0x72);
    if (*(u16 *)(e + 0x72) != 0) {
        s16 ax = (s16)((u16)TransformXCoord(e, (s16)*(u16 *)(e + 0x68)) - scrollX);
        s16 ay = (s16)((u16)TransformYCoord(e, (s16)*(u16 *)(e + 0x6A)) - scrollY);
        *(s16 *)(prim + 0x2A) = ax;
        *(s16 *)(prim + 0x2C) = ay;
    }
}
