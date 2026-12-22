/* =============================================================================
 * ShrineyGuardBossEventHandler.c  --  PC-port Shriney Guard / boss event dispatch
 * =============================================================================
 * Functional-C body for ShrineyGuardBossEventHandler
 * (asm/nonmatchings/bosses/ShrineyGuardBossEventHandler.s, 0x278).
 * Event callback on the boss entity:
 *   1      (anim trigger): FE_START_PROJECTILE (0x400B43A0) spawns the directional projectile at
 *          (x +/- 0x38, y - 0x32); FE_SCREEN_SHAKE (0x18443181) arms the screen-shake timer
 *          (gs +0x11A = 0x14); FE_START_FADE (0x46384180) clears gs +0x170 and spawns the
 *          fade overlay.
 *   0x1001 (player hit while vulnerable +0x115): decrement boss HP
 *          (PlayerState +0x1D via D_800A597C); state -> death pair
 *          (D_800A5BF8/FC) at 0 HP else hurt pair (D_800A5C00/04).
 *   0x1002 same HP handling; also releases the grab slot (+0x108) when the
 *          sender matches; returns the entity ("handled").
 *   0x1008 (grab request): claims +0x108 with the sender if free; returns 1.
 * ========================================================================== */
#include "common.h"
#include "Game/anim_frame_events.h"
#include "globals.h"

extern u8 *D_800A597C;   /* -> PlayerState (0x8009B1D8); +0x1D = boss HP */
extern u32 D_800A5BF8, D_800A5BFC;   /* death state pair */
extern u32 D_800A5C00, D_800A5C04;   /* hurt/looping-attack state pair */
extern void EntitySetState(void *entity, u32 newMarker, u32 newCallback);
extern u8 *AllocateFromHeap(void *heap, s32 size, s32 count, s32 flags);
extern void *InitDirectionalPositionEntity(void *e, s16 x, s16 y, s32 dir);
extern void *CreateFadeOverlayEntity(void *e);
extern void AddEntityToSortedRenderList(void *gs, void *entity);
extern void AddToZOrderList(void *gs, void *entity);

static void boss_take_hit(u8 *e) {
    if (e[0x115] != 0) {
        D_800A597C[0x1D] = (u8)(D_800A597C[0x1D] - 1);
        if (D_800A597C[0x1D] == 0) {
            EntitySetState(e, D_800A5BF8, D_800A5BFC);
        } else {
            EntitySetState(e, D_800A5C00, D_800A5C04);
        }
    }
}

void *ShrineyGuardBossEventHandler(void *entity, s32 event, s32 arg2, void *sender) {
    u8 *e = (u8 *)entity;
    u8 *gs = (u8 *)g_pGameState;
    void *result = NULL;

    switch (event & 0xFFFF) {
    case 1:
        if ((u32)arg2 == FE_START_PROJECTILE) {
            s32 dx = (e[0x74] != 0) ? 0x38 : -0x38;
            u8 *p = AllocateFromHeap(g_pBlbHeapBase, 0x108, 1, 0);
            p = (u8 *)InitDirectionalPositionEntity(
                p, (s16)(*(s16 *)(e + 0x68) + dx),
                (s16)(*(s16 *)(e + 0x6A) - 0x32), e[0x74] == 0);
            AddEntityToSortedRenderList(g_pGameState, p);
        } else if ((u32)arg2 == FE_SCREEN_SHAKE) {
            *(s16 *)(gs + 0x11A) = 0x14;
        } else if ((u32)arg2 == FE_START_FADE) {
            u8 *f;
            *(s32 *)(gs + 0x170) = 0;
            f = AllocateFromHeap(g_pBlbHeapBase, 0x24, 1, 0);
            AddToZOrderList(g_pGameState, CreateFadeOverlayEntity(f));
        }
        break;
    case 0x1001:
        boss_take_hit(e);
        break;
    case 0x1002:
        boss_take_hit(e);
        result = e;
        if (sender == *(void **)(e + 0x108)) {
            *(void **)(e + 0x108) = NULL;
        }
        break;
    case 0x1008:
        if (*(void **)(e + 0x108) == NULL) {
            *(void **)(e + 0x108) = sender;
            result = (void *)1;
        }
        break;
    default:
        break;
    }
    return result;
}
