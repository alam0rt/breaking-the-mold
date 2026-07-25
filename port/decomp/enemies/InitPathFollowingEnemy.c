/* =============================================================================
 * InitPathFollowingEnemy.c  --  PC-port shared path-following enemy ctor
 * =============================================================================
 * The shared constructor behind six enemy types (level 11 crashes without it).
 * Builds a collectible-shell entity, picks a looping ambience sound from the
 * spawn record's type word, remembers the spawn position at +0x110/+0x112 as
 * the path origin, then resolves the patrol path from the tilemap layer named
 * at record+0xC:
 *
 *   +0x114 path point array (4 bytes per point: s16 x, s16 y)
 *   +0x118 point count
 *   +0x11A path phase, seeded from frame_counter so a group of enemies on the
 *          same path does not march in lockstep
 *   +0x12C set when the path is closed (first point == last point, which is
 *          then dropped from the count)
 *
 * With no layer, an empty path or a zero point count the entity just sits at
 * its spawn position with a null path pointer.
 *
 * Transcribed from asm/nonmatchings/enemies/InitPathFollowingEnemy.s
 * (0x8003C5B8).
 * ========================================================================== */
#include "common.h"
#include "globals.h"
#include "Game/entity.h"
#include "Game/spracc_records.h"
#include <stdint.h>

extern void InitEntityWithSprite(void *entity, s32 spawnData, s16 zOrder, s16 worldX, s16 worldY);
extern void InitCollectibleEntity(Entity *e, u8 *spawn);   /* port/decomp/enemies */
extern u32  PlayEntityPositionSound(Entity *e, u32 soundId); /* real C, src/entity.c */
extern void GetEntitySpawnData(u8 *base, u32 layerIndex, u8 **outPtr, u16 *outWidth);
extern void InterpolateTimedPathPosition(u16 *time, s16 *out, u8 *pathData, s16 duration, s32 steps);
extern s32  GetTPage(s32 tp, s32 abr, s32 x, s32 y);

/* still-asm callbacks installed here (weak stubs until converted) */
extern void SoundEmitterTickCallback();
extern void EntityFollowPathWithWrapping();

extern u8 COLLECTIBLE_ENTITY_VTABLE[] asm("D_80010DE4");
extern u8 VT_PATH_ENEMY[]             asm("D_80010DA4");

Entity *InitPathFollowingEnemy(Entity *e, u8 *spawn, s32 spriteDef, u8 flagA,
                               u8 flagB, u8 flagC) {
    u8 *tail = (u8 *)e;
    RenderSpriteObj *ctx;
    u8 *record;
    u16 layerIndex;
    s16 *path;
    s32 cx, cy;

    InitEntityWithSprite(e, spriteDef, 0x3CA,
                         *(s16 *)(spawn + 8),
                         (s16)(*(u16 *)(spawn + 10) - 1));
    e->collisionVtable = COLLECTIBLE_ENTITY_VTABLE;
    InitCollectibleEntity(e, spawn);
    record = *(u8 **)(tail + 0x100);
    e->collisionVtable = VT_PATH_ENEMY;
    tail[0x12C] = 0;
    tail[0x12D] = flagC;

    switch (*(u16 *)(record + 0x12)) {
    case 0x0A:
        *(u32 *)(tail + 0x128) = PlayEntityPositionSound(e, 0x7C108242);
        tail[0x10D] = 1;
        break;
    case 0x1B:
        *(u32 *)(tail + 0x128) = PlayEntityPositionSound(e, 0x68009240);
        tail[0x10D] = 1;
        break;
    case 0x1A:
        *(u32 *)(tail + 0x128) = PlayEntityPositionSound(e, 0x7C108244);
        tail[0x10D] = 1;
        break;
    case 0x54:
        *(u32 *)(tail + 0x128) = PlayEntityPositionSound(e, 0x42C11270);
        break;
    case 0x60:
        *(u32 *)(tail + 0x128) = PlayEntityPositionSound(e, 0xC2820C70);
        break;
    default:
        *(s32 *)(tail + 0x128) = -1;
        break;
    }

    e->tickMarker = -0x10000;
    e->tickCallback = (EntityCallback)SoundEmitterTickCallback;

    *(s32 *)(tail + 0x120) = spriteDef;
    tail[0x11D] = flagA;
    tail[0x11E] = flagB;
    *(u16 *)(tail + 0x110) = (u16)e->worldX;
    *(u16 *)(tail + 0x112) = (u16)e->worldY;

    ctx = (RenderSpriteObj *)e->spriteContext;
    cx = ctx->vramX;
    cy = ctx->vramY;
    ctx->tpage = GetTPage(ctx->colorMode, 1, cx & -0x40, cy & -0x100);

    *(s16 *)(tail + 0x124) = 0;
    layerIndex = *(u16 *)(*(u8 **)(tail + 0x100) + 0xC);
    if (layerIndex != 0) {
        e->renderMarker = -0x10000;
        e->renderCallback = (EntityCallback)EntityFollowPathWithWrapping;

        GetEntitySpawnData((u8 *)g_pGameState, layerIndex,
                           (u8 **)(tail + 0x114), (u16 *)(tail + 0x118));

        if (*(s16 *)(tail + 0x118) != 0) {
            s16 out[2];
            u32 span = (u32)(*(s16 *)(tail + 0x118) << 3);

            *(s16 *)(tail + 0x11A) = (s16)(g_pGameState->frame_counter % span);
            InterpolateTimedPathPosition((u16 *)(tail + 0x11A), out,
                                         *(u8 **)(tail + 0x114),
                                         *(s16 *)(tail + 0x118), 8);
            e->worldX = (s16)(*(u16 *)(tail + 0x110) + (u16)out[0]);
            e->worldY = (s16)(*(u16 *)(tail + 0x112) + (u16)out[1]);
        } else {
            layerIndex = 0;
        }

        /* closed loop? drop the duplicated final point and flag it */
        path = *(s16 **)(tail + 0x114);
        {
            s16 *last = (s16 *)((u8 *)path + (*(s16 *)(tail + 0x118) << 2));
            if (last[-2] == path[0] && last[-1] == path[1]) {
                tail[0x12C] = 1;
                *(s16 *)(tail + 0x118) = (s16)(*(u16 *)(tail + 0x118) - 1);
            }
        }

        if (layerIndex != 0) {
            return e;
        }
    }

    *(s32 *)(tail + 0x114) = 0;
    e->worldX = *(s16 *)(tail + 0x110);
    e->worldY = *(s16 *)(tail + 0x112);
    return e;
}
