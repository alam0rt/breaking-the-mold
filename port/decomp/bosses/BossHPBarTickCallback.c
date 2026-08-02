/* =============================================================================
 * BossHPBarTickCallback.c  --  PC-port boss HP bar tick
 * =============================================================================
 * Functional-C body for BossHPBarTickCallback
 * (asm/nonmatchings/bosses/BossHPBarTickCallback.s, 0x128).
 * Per-frame HUD tick: maps the boss HP byte (PlayerState +0x1D via
 * D_800A597C) onto the bar sprite's animation frame (maxFrames at entity
 * +0x100, frame = max - hp, clamped to max-1). When HP reaches zero, fires
 * the GameState notify slot (+0x8 base / +0xA marker / +0xC fn-or-table,
 * the standard gs callback-table dispatch) with event 3 = "boss defeated".
 * Only touches the animation when the target frame differs from the current
 * one (+0xDA), then runs the generic EntityUpdateCallback.
 * ========================================================================== */
#include "common.h"
#include "globals.h"

extern u8 *D_800A597C;   /* -> PlayerState (0x8009B1D8) */
extern void SetAnimationFrameIndex(void *entity, u32 value);
extern void SetAnimationTargetFrameIndex(void *entity, u32 value);
extern void EntitySetRenderFlags(void *entity, u8 value);
extern void EntityUpdateCallback(void *entity, u32 param2, s16 param3);

typedef void (*GsNotifyCB)(void *obj, s32 event, s32 a2, void *sender);

void BossHPBarTickCallback(void *entity) {
    u8 *e = (u8 *)entity;
    u8 *gs = (u8 *)g_pGameState;
    s32 maxF = e[0x100];
    s32 hp = D_800A597C[0x1D];
    s32 frame = maxF - hp;

    if (frame > maxF - 1) {
        if (hp == 0) {
            s16 idx = *(s16 *)(gs + 0xA);
            if (idx != 0) {
                GsNotifyCB fn;
                s32 arg = 0;
                s32 off = *(s16 *)(gs + 0x8);
                if (idx > 0) {
                    u8 *tab = *(u8 **)(gs + *(s16 *)(gs + 0xC));
                    arg = *(s32 *)(tab + idx * 8 - 8);
                    fn = *(GsNotifyCB *)(tab + idx * 8 - 4);
                    off += (s16)arg;
                } else {
                    fn = *(GsNotifyCB *)(gs + 0xC);
                }
                fn(gs + off, 3, 0, e);
            }
        }
        frame = e[0x100] - 1;
    }
    if (*(s16 *)(e + 0xDA) != frame) {
        SetAnimationTargetFrameIndex(e, (u32)frame);
        SetAnimationFrameIndex(e, (u32)frame);
        EntitySetRenderFlags(e, 0);
    }
    EntityUpdateCallback(e, 0, 0);
}
