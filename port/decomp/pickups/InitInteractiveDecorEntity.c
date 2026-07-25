/* =============================================================================
 * InitInteractiveDecorEntity.c  --  PC-port collidable path-following decor
 * =============================================================================
 * Ctor for the interactive decor type on level 13. Same base as the other
 * path-decor pickups but it installs BOTH a tick and an event handler (the
 * decor reacts to the player touching it) and starts the path immediately
 * (InitPathFollowingDecorEntity flag = 1).
 *
 * Transcribed from asm/nonmatchings/pickups/InitInteractiveDecorEntity.s
 * (0x8002FB84). Stubbing this ctor segfaulted level 13 on the first tick.
 * ========================================================================== */
#include "common.h"
#include "globals.h"
#include "Game/entity.h"
#include "Game/spracc_records.h"
#include <stdint.h>

extern void InitEntityWithSprite(void *entity, s32 spawnData, s16 zOrder, s16 worldX, s16 worldY);
extern void InitPathFollowingDecorEntity(void *e, void *data, u8 flag);
extern s32 GetTPage(s32 tp, s32 abr, s32 x, s32 y);
extern void DecorEntityTickWithCollision(void);   /* still-asm (weak stub) */
extern void DecorEntityCollisionHandler(void);    /* still-asm (weak stub) */

extern u8 VT_PATH_DECOR[]        asm("D_80010870");
extern u8 VT_INTERACTIVE_DECOR[] asm("D_80010670");

extern u32 D_8009B234[];         /* sprite list, sprite_def_lists.c */

Entity *InitInteractiveDecorEntity(Entity *e, u8 *spawn) {
    RenderSpriteObj *ctx;
    s32 cx, cy;

    InitEntityWithSprite(e, (s32)(uintptr_t)D_8009B234, 0x3DE,
                         *(s16 *)(spawn + 8), *(s16 *)(spawn + 10));
    e->collisionVtable = VT_PATH_DECOR;
    InitPathFollowingDecorEntity(e, spawn, 1);
    e->collisionVtable = VT_INTERACTIVE_DECOR;
    e->allocSize = 0x454;

    e->tickMarker = -0x10000;
    e->tickCallback = (EntityCallback)DecorEntityTickWithCollision;

    e->eventMarker = -0x10000;
    e->eventCallback = (EntityCallback)DecorEntityCollisionHandler;

    ctx = (RenderSpriteObj *)e->spriteContext;
    cx = ctx->vramX;
    cy = ctx->vramY;
    ctx->tpage = GetTPage(ctx->colorMode, 1, cx & -0x40, cy & -0x100);
    return e;
}
