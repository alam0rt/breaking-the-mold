/* =============================================================================
 * boss_inits.c  --  PC-port Shriney Guard + Joe-Head-Joe constructors
 * =============================================================================
 * The two bosses share one shape (transcribed from
 * asm/nonmatchings/bosses/InitShrineyGuardBoss.s @ 0x8004AF64 and
 * InitJoeHeadJoeBoss.s @ 0x8004C0EC):
 *
 *   1. build the boss body from its sprite roster (CreateCollectibleFromSpawn),
 *      install the boss vtable and seed PlayerState.boss_hp;
 *   2. allocate a separate 0x104-byte HP-bar entity, give it the boss HUD
 *      vtable and BossHPBarTickCallback, park it at a fixed screen position
 *      with z 0x2710 (in front of everything) and the identity world-position
 *      move callbacks, copy the boss HP into its +0x100, and register it;
 *   3. resolve the boss's own position through its move-callback FSM slots,
 *      reset all four scale fields to 1.0 and clear those slots;
 *   4. remember the destination level from the spawn record, snap to the floor;
 *   5. install the per-boss event/render callback and enter the start state.
 *
 * Note the ROM allocates 0x104 bytes here, not 0x2710 -- 0x2710 is the HP
 * bar's z-order argument to InitEntitySprite. The src/bosses.c plate comment
 * reads it as an "auxiliary sprite stack" allocation size; the disassembly
 * does not support that.
 * ========================================================================== */
#include "common.h"
#include "globals.h"
#include "Game/entity.h"
#include "Game/player_state.h"
#include <stdint.h>

extern Entity *CreateCollectibleFromSpawn(Entity *e, u8 *spawn, u32 *spriteList);
extern u8   *AllocateFromHeap(void *heap, u32 size, u32 count, u8 flag);
extern Entity *InitEntitySprite(Entity *entity, u32 spriteId, s32 z, s16 x, s16 y, s32 flags);
extern void  SetAnimationTargetFrameIndex(void *e, u32 id);
extern void  SetAnimationFrameIndex(void *e, u32 frame);
extern void  EntitySetRenderFlags(void *e, u8 flags);
extern void  AddEntityToSortedRenderList(void *gs, void *entity);
extern void  EntitySetState(Entity *e, u32 marker, EntityCallback fn);
extern s16   GetEntityXPosition(Entity *e);     /* real C, src/anim.c */
extern s16   GetEntityYPosition(Entity *e);     /* real C, src/anim.c */
extern u32   EntityApplyMovementCallbacks(Entity *e, s16 x, s16 y);
extern s32   CalcEntityYFromTileHeight(Entity *e, u32 tileIdx, s16 worldX, s32 candidateY);
extern s32   GetWorldPositionX(Entity *entity, s16 localX);
extern s32   GetWorldPositionY(Entity *entity, s16 localY);
extern void  ApplyAnimationPositionOffsets(void);   /* still-asm (weak stub) */
extern void  BossHPBarTickCallback(void);           /* still-asm (weak stub) */
extern void  ShrineyGuardBossEventHandler(void);                /* still-asm (weak stub) */
extern void  JoeHeadJoeSetIdleState(Entity *e);     /* still-asm (weak stub) */

extern u8 VT_SHRINEY_GUARD[]  asm("D_800112A8");
extern u8 VT_JOE_HEAD_JOE[]   asm("D_80011288");
extern u8 VT_BOSS_HP_BAR[]    asm("D_800112E8");

extern u32 D_8009BA88[];     /* Shriney Guard sprite roster  */
extern u32 D_8009BAAC[];     /* Joe-Head-Joe sprite roster   */

extern PlayerState *PLAYER_STATE_DATA asm("D_800A597C");
extern u32 BOSS_INIT_MARKER      asm("D_800A5BE8");
extern EntityCallback BOSS_INIT_FN asm("D_800A5BEC");

/* The shared HP-bar entity: a HUD-layer sprite at a fixed screen position,
 * carrying the boss's hit points in its +0x100. */
static Entity *make_hp_bar(u32 spriteId, s16 x, s16 y, u8 hp) {
    Entity *bar = (Entity *)AllocateFromHeap(g_pBlbHeapBase, 0x104, 1, 0);

    InitEntitySprite(bar, spriteId, 0x2710, x, y, 0);
    bar->collisionVtable = VT_BOSS_HP_BAR;
    bar->tickMarker = -0x10000;
    bar->tickCallback = (EntityCallback)BossHPBarTickCallback;
    SetAnimationTargetFrameIndex(bar, 0);
    SetAnimationFrameIndex(bar, 0);
    EntitySetRenderFlags(bar, 0);
    bar->moveMarkerX = -0x10000;
    bar->moveCallbackX = (EntityCoordCallback)GetWorldPositionX;
    bar->moveMarkerY = -0x10000;
    bar->moveCallbackY = (EntityCoordCallback)GetWorldPositionY;
    *(u8 *)((u8 *)bar + 0x100) = hp;
    AddEntityToSortedRenderList(g_pGameState, bar);
    return bar;
}

/* Steps 3+4, identical in both bosses: re-resolve the position through the
 * move-callback slots, reset the scales, clear the slots, latch the spawn
 * record's destination level, then snap down onto the floor tile. */
static void boss_place(Entity *e) {
    u8 *tail = (u8 *)e;
    u32 tile;

    e->worldX = GetEntityXPosition(e);
    e->worldY = GetEntityYPosition(e);

    e->scalePowerupX = 0x10000;
    e->scalePowerupY = 0x10000;
    e->scaleRender   = 0x10000;
    e->scaleRender2  = 0x10000;

    e->moveMarkerX = 0;
    e->moveCallbackX = NULL;
    e->moveMarkerY = 0;
    e->moveCallbackY = NULL;

    /* destination level, pointer-chased out of the spawn record */
    tail[0x110] = (u8)*(s32 *)(*(u8 **)(tail + 0x100) + 0xC);

    tile = EntityApplyMovementCallbacks(e, e->worldX, (s16)(e->worldY + 2)) & 0xFF;
    if (tile != 0 && tile < 0x3C) {
        e->worldY = (s16)CalcEntityYFromTileHeight(e, tile, e->worldX,
                                                   (s32)(s16)((u16)e->worldY + 2));
    }
}

Entity *InitShrineyGuardBoss(Entity *e, u8 *spawn) {
    u8 *tail = (u8 *)e;

    CreateCollectibleFromSpawn(e, spawn, D_8009BA88);
    e->collisionVtable = VT_SHRINEY_GUARD;
    PLAYER_STATE_DATA->boss_hp = 3;

    make_hp_bar(0xA8482860, 0xA2, 0xF0, PLAYER_STATE_DATA->boss_hp);
    boss_place(e);

    e->eventMarker = -0x10000;
    e->eventCallback = (EntityCallback)ShrineyGuardBossEventHandler;
    tail[0x114] = 0;
    tail[0x112] = 0;
    EntitySetState(e, BOSS_INIT_MARKER, BOSS_INIT_FN);
    tail[0x112] = 0xB4;      /* 180-frame idle timeout */
    tail[0x115] = 1;
    return e;
}

Entity *InitJoeHeadJoeBoss(Entity *e, u8 *spawn) {
    u8 *tail = (u8 *)e;

    CreateCollectibleFromSpawn(e, spawn, D_8009BAAC);
    e->collisionVtable = VT_JOE_HEAD_JOE;
    PLAYER_STATE_DATA->boss_hp = 5;

    make_hp_bar(0x06101DB0, 0xA2, 0xF4, PLAYER_STATE_DATA->boss_hp);
    *(s32 *)(tail + 0x118) = -1;
    boss_place(e);

    e->renderMarker = -0x10000;
    e->renderCallback = (EntityCallback)ApplyAnimationPositionOffsets;
    JoeHeadJoeSetIdleState(e);
    *(s16 *)(tail + 0x112) = 0xB4;
    tail[0x114] = 0;
    tail[0x115] = 0;
    tail[0x116] = 0;
    return e;
}
