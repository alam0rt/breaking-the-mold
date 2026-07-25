/* =============================================================================
 * InitUniverseEnemaCollectible.c  --  PC-port type-### "universe enema" pickup
 * =============================================================================
 * Ctor for the Universe Enema collectible (level 12). Same shape as the other
 * path-following pickups in pickup_inits.c: sprite + path-decor base, swap in
 * the pickup collision vtable, install the tick callback, then re-derive the
 * sprite's tpage from its VRAM position.
 *
 * Transcribed from asm/nonmatchings/pickups/InitUniverseEnemaCollectible.s
 * (0x8002EDC4). Stubbing this ctor left an uninitialised entity behind and
 * segfaulted level 12 on the first tick.
 * ========================================================================== */
#include "common.h"
#include "globals.h"
#include "Game/entity.h"
#include "Game/spracc_records.h"

extern Entity *InitEntitySprite(Entity *entity, u32 spriteId, s32 z, s16 x, s16 y, s32 flags);
extern void InitPathFollowingDecorEntity(void *e, void *data, u8 flag);
extern s32 GetTPage(s32 tp, s32 abr, s32 x, s32 y);
extern void CollectibleUniverseEnemaTickCallback(void); /* still-asm (weak stub) */

extern u8 VT_PATH_DECOR[]        asm("D_80010870");
extern u8 VT_UNIVERSE_ENEMA[]    asm("D_80010750");

Entity *InitUniverseEnemaCollectible(Entity *e, u8 *spawn) {
    RenderSpriteObj *ctx;
    s32 cx, cy;

    InitEntitySprite(e, 0x6A351094, 0x3DE,
                     *(s16 *)(spawn + 8), *(s16 *)(spawn + 10), 0);
    e->collisionVtable = VT_PATH_DECOR;
    InitPathFollowingDecorEntity(e, spawn, 0);
    e->collisionVtable = VT_UNIVERSE_ENEMA;

    e->tickMarker = -0x10000;
    e->tickCallback = (EntityCallback)CollectibleUniverseEnemaTickCallback;

    ((RenderSpriteObj *)e->spriteContext)->id = 0x3E0;

    ctx = (RenderSpriteObj *)e->spriteContext;
    cx = ctx->vramX;
    cy = ctx->vramY;
    ctx->tpage = GetTPage(ctx->colorMode, 1, cx & -0x40, cy & -0x100);
    return e;
}
