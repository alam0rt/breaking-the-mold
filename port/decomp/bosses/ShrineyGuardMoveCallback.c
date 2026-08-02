/* =============================================================================
 * ShrineyGuardMoveCallback.c  --  PC-port Shriney Guard slam movement
 * =============================================================================
 * Functional-C body for ShrineyGuardMoveCallback
 * (asm/nonmatchings/bosses/ShrineyGuardMoveCallback.s, 0xD4).
 * Per-frame while the boss slams across the arena: integrates the 16.16 X
 * position (+0x68 whole / +0x6C fraction) by the velocity (+0x118) in the
 * facing direction (+0x74). Accelerates by 0x8000/frame (capped 0x50000) for
 * the first 0x19 frames (+0x11C counter), then decelerates by 0x1800/frame;
 * at rest, transitions to the ready-attack state (D_800A5C08/0C pair =
 * ShrineyGuardReadyAttackState). Cf. the plate notes at src/bosses.c:794.
 * ========================================================================== */
#include "common.h"
#include "globals.h"

extern u32 D_800A5C08;   /* ready-attack state marker */
extern u32 D_800A5C0C;   /* ready-attack state callback (fn-pointer word) */
extern void EntitySetState(void *entity, u32 newMarker, u32 newCallback);

void ShrineyGuardMoveCallback(void *entity) {
    u8 *e = (u8 *)entity;
    s32 pos = ((s32)*(s16 *)(e + 0x68) << 16) + *(u16 *)(e + 0x6C);
    s32 vel;

    e[0x11C] = (u8)(e[0x11C] + 1);
    if (e[0x74] == 0) {
        pos -= *(s32 *)(e + 0x118);
    } else {
        pos += *(s32 *)(e + 0x118);
    }
    *(s16 *)(e + 0x68) = (s16)(pos >> 16);
    *(u16 *)(e + 0x6C) = (u16)pos;

    if (e[0x11C] >= 0x19) {
        vel = *(s32 *)(e + 0x118) - 0x1800;
        if (vel < 0) {
            vel = 0;
        }
        *(s32 *)(e + 0x118) = vel;
        if (vel == 0) {
            EntitySetState(e, D_800A5C08, D_800A5C0C);
        }
    } else {
        vel = *(s32 *)(e + 0x118) + 0x8000;
        if (vel > 0x50000) {
            vel = 0x50000;
        }
        *(s32 *)(e + 0x118) = vel;
    }
}
