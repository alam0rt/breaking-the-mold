/* =============================================================================
 * EnemyUpdateWithCollisionAndDeath.c  --  PC-port boss/enemy tick + death
 * =============================================================================
 * Functional-C body for EnemyUpdateWithCollisionAndDeath
 * (asm/nonmatchings/bosses/EnemyUpdateWithCollisionAndDeath.s, 0x26C).
 * Per-frame: runs the generic entity update, the standard player-collision
 * probe (CollisionCheckWrapper(2, 0x1000, mode+0x10C) unless mode==2), then
 * handles the death latch (+0x106): notify the owning object's callback slot
 * (+0x108, event 0x1009 = "child died"), clear the spawn record's alive bit
 * (+0x100 -> +0x16 bit0, only when its +0x10 bit0 is set), fire the
 * GameState notify slot with event 3, mark +0x107 done, and spawn the death
 * particle (sprite 0x98004092) at (+0x68, +0x6A-0x14) on the render list.
 * ========================================================================== */
#include "common.h"
#include "globals.h"

extern void EntityUpdateCallback(void *entity, u32 param2, s16 param3);
extern void CollisionCheckWrapper(void *entity, u16 a1, u16 a2, u32 a3);
extern u8 *AllocateFromHeap(void *heap, s32 size, s32 count, s32 flags);
extern void *InitParticleEntity(void *e, u32 spriteId, u32 packedXY, u8 facing,
                                s32 scale, s16 z, u8 flags);
extern long GetTPage(int tp, int abr, int x, int y);
extern void AddEntityToSortedRenderList(void *gs, void *entity);

typedef void (*GsNotifyCB)(void *obj, s32 event, s32 a2, void *sender);

/* Resolve + invoke the standard callback slot at base+0x8/+0xA/+0xC. */
static void notify_slot(u8 *base, s32 event, void *sender) {
    s16 idx = *(s16 *)(base + 0xA);
    GsNotifyCB fn;
    s32 arg = 0;
    s32 off;
    if (idx == 0) {
        return;
    }
    if (idx > 0) {
        u8 *tab = *(u8 **)(base + *(s16 *)(base + 0xC));
        arg = *(s32 *)(tab + idx * 8 - 8);
        fn = *(GsNotifyCB *)(tab + idx * 8 - 4);
    } else {
        fn = *(GsNotifyCB *)(base + 0xC);
    }
    off = *(s16 *)(base + 0x8);
    if (idx > 0) {
        off += (s16)arg;
    }
    fn(base + off, event, 0, sender);
}

void EnemyUpdateWithCollisionAndDeath(void *entity) {
    u8 *e = (u8 *)entity;
    u8 mode = e[0x10C];

    EntityUpdateCallback(e, 0, 0);
    if (mode != 2) {
        CollisionCheckWrapper(e, 2, 0x1000, mode);
    }
    if (e[0x106] != 0) {
        u8 *owner = *(u8 **)(e + 0x108);
        u8 *rec;
        u8 *p;
        u8 *ctx;
        u16 x, y;

        if (owner != NULL) {
            notify_slot(owner, 0x1009, e);
        }
        rec = *(u8 **)(e + 0x100);
        if (rec != NULL && (rec[0x10] & 1)) {
            rec[0x16] &= 0xFE;          /* clear spawn-record alive bit */
            *(u8 **)(e + 0x100) = NULL;
        }
        notify_slot((u8 *)g_pGameState, 3, e);
        e[0x107] = 1;

        x = *(u16 *)(e + 0x68);
        y = (u16)(*(u16 *)(e + 0x6A) - 0x14);
        p = AllocateFromHeap(g_pBlbHeapBase, 0x108, 1, 0);
        p = (u8 *)InitParticleEntity(p, 0x98004092,
                                     ((u32)y << 16) | x,
                                     e[0x74], *(s32 *)(e + 0x50), 0x3D4, 0);
        ctx = *(u8 **)(p + 0x34);
        *(s16 *)(ctx + 0x24) = (s16)(GetTPage(ctx[0x32], 1,
                                              *(s16 *)(ctx + 0x10) & ~0x3F,
                                              *(s16 *)(ctx + 0x12) & ~0xFF)
                                     & 0xFFFF);
        AddEntityToSortedRenderList(g_pGameState, p);
    }
}
