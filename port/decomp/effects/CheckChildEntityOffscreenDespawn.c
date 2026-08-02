/* =============================================================================
 * CheckChildEntityOffscreenDespawn.c  --  PC-port offscreen child culler
 * =============================================================================
 * Functional-C body for CheckChildEntityOffscreenDespawn
 * (asm/nonmatchings/effects/CheckChildEntityOffscreenDespawn.s, 0x8003601C,
 * 0x9C). Per-frame tick: once the entity AND its spawn record (+0x78) are both
 * off-screen, clears the record's alive bit (+0x16 bit0), drops the record
 * pointer, marks the sprite context's visible byte (+0xA) and sets the
 * self-despawn flag (+0x7C). Same cull idiom as the enemies.c
 * OffscreenCull family, minus the gs notify-slot dispatch tail.
 * ========================================================================== */
#include "common.h"
#include "globals.h"

extern u32 IsEntityOffScreen(void *entity);
extern u32 IsEntityOffScreen_EntityLoop(void *gs, s16 *spawnRec);

void CheckChildEntityOffscreenDespawn(void *entity) {
    u8 *e = (u8 *)entity;
    s32 off = 0;
    u8 *rec;
    u8 *ctx;

    if ((IsEntityOffScreen(e) & 0xFF) != 0) {
        off = (IsEntityOffScreen_EntityLoop(g_pGameState,
                                            *(s16 **)(e + 0x78)) & 0xFF) != 0;
    }
    if (off) {
        rec = *(u8 **)(e + 0x78);
        if (rec != NULL) {
            rec[0x16] &= 0xFE;          /* clear spawn-record alive bit */
            *(u8 **)(e + 0x78) = NULL;
        }
        ctx = *(u8 **)(e + 0x34);
        if (ctx != NULL) {              /* PSX derefs NULL harmlessly; guard on PC */
            ctx[0xA] = 0;
        }
        e[0x7C] = 1;                    /* request destruction */
    }
}
