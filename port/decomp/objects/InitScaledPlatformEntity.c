/* =============================================================================
 * InitScaledPlatformEntity.c  --  PC-port scaled platform constructor
 * =============================================================================
 * Functional-C body for InitScaledPlatformEntity
 * (asm/nonmatchings/enemies/InitScaledPlatformEntity.s, 0x1F4).
 * Builds a platform from its spawn record (rec +0x8/+0xA position, +0x12
 * subtype). Subtypes 0x22/0x23/0x24 are the pseudo-3D road platforms: scale
 * factors seeded from gs +0x11C (X) and the PAL/NTSC screen height (Y:
 * 2.0 vs 2.09375), world X pre-divided by the scale, and the
 * moveCallbackX/Y slots pointed at ScaleXByEntityScale /
 * WorldToScreenYWithParallax with mode 0xE + horizon line (+0x10E). Other
 * subtypes get the standard scale callbacks. Ends hidden/disabled
 * (D_800A5AE0/AE4 = EntityHideAndDisable) until the activation event.
 * ========================================================================== */
#include "common.h"
#include "globals.h"

extern void *SCALED_PLATFORM_ENTITY_VTABLE asm("D_80011168");
extern u32 D_800A5AE0, D_800A5AE4;   /* hide-and-disable state pair */
extern void InitEntityWithSprite(void *entity, s32 spawnData, s16 zOrder,
                                 s16 worldX, s16 worldY);
extern void SetupEntityScaleCallbacks(void *entity);
extern long GetTPage(int tp, int abr, int x, int y);
extern void EntitySetState(void *entity, u32 newMarker, u32 newCallback);
extern void ScaleXByEntityScale(void);
extern void WorldToScreenYWithParallax(void);

void *InitScaledPlatformEntity(void *entity, void *spawnRec, s32 spawnData) {
    u8 *e = (u8 *)entity;
    u8 *rec = (u8 *)spawnRec;
    u8 *gs = (u8 *)g_pGameState;
    u8 *base = (u8 *)g_pBlbHeapBase;
    u8 *ctx;
    u16 subtype;

    InitEntityWithSprite(e, spawnData, 0x3CA, *(s16 *)(rec + 0x8),
                         (s16)(*(s16 *)(rec + 0xA) - 1));
    *(void **)(e + 0x18) = &SCALED_PLATFORM_ENTITY_VTABLE;
    *(s32 *)(e + 0x100) = spawnData;
    *(s16 *)(e + 0x10) = 0x384;
    *(u8 **)(e + 0x108) = rec;

    subtype = *(u16 *)(rec + 0x12);
    if ((u32)(subtype - 0x22) < 2 || subtype == 0x24) {
        s32 sc = *(s32 *)(gs + 0x11C) * 2;
        s32 sy;
        *(s32 *)(e + 0x50) = sc;
        *(s32 *)(e + 0x58) = sc;
        sy = (*(s16 *)(base + 0x2) == 0xF0) ? 0x20000 : 0x21800;
        *(s32 *)(e + 0x54) = sy;
        *(s32 *)(e + 0x5C) = sy;
        *(u16 *)(e + 0x6A) = 0;
        *(s16 *)(e + 0x68) =
            (s16)(((s32)*(s16 *)(e + 0x68) << 16) / *(s32 *)(e + 0x58));
        *(s32 *)(e + 0x24) = 0;
        *(s16 *)(e + 0x26) = -1;
        *(void **)(e + 0x28) = (void *)ScaleXByEntityScale;
        *(s32 *)(e + 0x2C) = 0;
        *(s16 *)(e + 0x2E) = -1;
        *(void **)(e + 0x30) = (void *)WorldToScreenYWithParallax;
        *(s16 *)(e + 0x10C) = 0xE;
        *(s16 *)(e + 0x10E) = (s16)(*(u16 *)(base + 0x2) - 0x7C);
    } else {
        *(s16 *)(e + 0x10C) = 0;
        *(s16 *)(e + 0x10E) = 0;
        SetupEntityScaleCallbacks(e);
    }
    ctx = *(u8 **)(e + 0x34);
    e[0x104] = 0;
    e[0x105] = 0;
    *(s16 *)(ctx + 0x24) = (s16)(GetTPage(ctx[0x32], 1,
                                          *(s16 *)(ctx + 0x10) & ~0x3F,
                                          *(s16 *)(ctx + 0x12) & ~0xFF)
                                 & 0xFFFF);
    EntitySetState(e, D_800A5AE0, D_800A5AE4);
    *(s16 *)(e + 0x12) = 0;
    *(s16 *)(e + 0x70) = 0;
    /* the matched entinit.c callers chain the PSX $v0 passthrough into
     * AddEntityToSortedRenderList -- return the entity explicitly on PC */
    return e;
}
