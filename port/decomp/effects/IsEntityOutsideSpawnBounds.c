/* =============================================================================
 * IsEntityOutsideSpawnBounds.c  --  PC-port spawn-record visibility test
 * =============================================================================
 * Functional-C body for IsEntityOutsideSpawnBounds
 * (asm/nonmatchings/effects/IsEntityOutsideSpawnBounds.s, 0xD4).
 * Tests the entity's spawn record (+0x100: box at +0x8/+0xA .. +0xC/+0xE)
 * against the camera view (gs +0x44/+0x46 attenuated by the entity's 16.16
 * parallax factors +0x60/+0x64) padded by 16px on every side; returns 1 when
 * the record lies fully outside. The despawn probe for parallax-space
 * decorations.
 * ========================================================================== */
#include "common.h"
#include "globals.h"

s32 IsEntityOutsideSpawnBounds(void *entity) {
    u8 *e = (u8 *)entity;
    u8 *gs = (u8 *)g_pGameState;
    u8 *base = (u8 *)g_pBlbHeapBase;
    s16 camX = *(s16 *)(gs + 0x44);
    s16 camY = *(s16 *)(gs + 0x46);
    s32 fx = *(s32 *)(e + 0x60);
    s32 fy = *(s32 *)(e + 0x64);
    s16 sx = (fx != 0x10000) ? (s16)((u32)(camX * fx) >> 16) : camX;
    s16 sy = (fy != 0x10000) ? (s16)((u32)(camY * fy) >> 16) : camY;
    u8 *rec = *(u8 **)(e + 0x100);

    if (*(s16 *)(rec + 0xC) < sx - 0x10 ||
        sx + *(s16 *)(base + 0x0) + 0x10 < *(s16 *)(rec + 0x8) ||
        *(s16 *)(rec + 0xE) < sy - 0x10 ||
        sy + *(s16 *)(base + 0x2) + 0x10 < *(s16 *)(rec + 0xA)) {
        return 1;
    }
    return 0;
}
