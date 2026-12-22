#include "common.h"
#include "functions.h"
#include "Game/blb_records.h"
#include "Game/player_state.h"
#include "Game/callback_slot.h"
#include "Game/asset_ids.h"
#include "globals.h"
#include "Game/fsm_dispatch.h"
#include "Game/pickups_entities.h"
u32 D_800A59A0[2] asm("D_800A59A0") = {0x32444E45, 0x00000000};
extern u8 PATH_DECOR_COLLISION_VTABLE[] asm("D_80010870");
extern SpriteEntity *InitEntityWithSprite(SpriteEntity *entity, u8 *spriteDef, s32 z, s16 x, s16 y);
extern Entity *InitEntitySprite(Entity *entity, u32 spriteId, s32 z, s16 x, s16 y, s32 flags);
extern void InitPathFollowingDecorEntity(TimedPathEntity *e, DecorSpawnData *data, u8 flag);

TimedPathEntity *InitPathDecorEntity(TimedPathEntity *e, DecorSpawnData *data, u8 *spriteDef, u32 mask, u8 flag) {
    InitEntitySprite((Entity *)&e->sprite, (u32)spriteDef, 0x3DE, data->x, data->y, mask & 0xFF);
    e->sprite.base.collisionVtable = PATH_DECOR_COLLISION_VTABLE;
    InitPathFollowingDecorEntity(e, data, flag);
    return e;
}

TimedPathEntity *InitPathDecorEntityWithSprite(TimedPathEntity *e, DecorSpawnData *data, u8 *spriteDef, u8 flag) {
    InitEntityWithSprite(&e->sprite, spriteDef, 0x3DE, data->x, data->y);
    e->sprite.base.collisionVtable = PATH_DECOR_COLLISION_VTABLE;
    InitPathFollowingDecorEntity(e, data, flag);
    return e;
}

TimedPathEntity *InitPathDecorNoData(TimedPathEntity *e, s32 x, s32 y, u8 *spriteDef, u8 flag) {
    InitEntitySprite((Entity *)&e->sprite, (u32)spriteDef, 0x3DE, (s16)x, (s16)y, flag);
    e->sprite.base.collisionVtable = PATH_DECOR_COLLISION_VTABLE;
    InitPathFollowingDecorEntity(e, NULL, 1);
    return e;
}

TimedPathEntity *InitPathDecorNoDataWithSprite(TimedPathEntity *e, s32 x, s32 y, u8 *spriteDef) {
    InitEntityWithSprite(&e->sprite, spriteDef, 0x3DE, (s16)x, (s16)y);
    e->sprite.base.collisionVtable = PATH_DECOR_COLLISION_VTABLE;
    InitPathFollowingDecorEntity(e, NULL, 1);
    return e;
}

INCLUDE_ASM("build/cxx", InitPathFollowingDecorEntity); /* src/cxx/pickup_path.cc */

INCLUDE_ASM("build/cxx", UpdateDecorEntityTriggerColors); /* src/cxx/zone_tint.cc */

INCLUDE_ASM("build/cxx", DecorEntityTickWithOffscreenCheck); /* src/cxx/pickups_made.cc */

Entity *EntityCollisionHandler_SpecialTrigger(InteractiveDecorEntity *e, u16 event) {
    Entity *r = NULL;
    if ((event & 0xFFFF) == EVT_SET_STATE_FLAG) {
        r = &e->sprite.base;
        e->triggerState = 1;
        e->sprite.base.collisionMask = 0;
    }
    return r;
}

/* Two-bit collision dispatcher: on event 0x1016 marks the entity (+0x11D = 1,
 * clears the +0x12 word) and on event 2 forwards to EntityProcessCallbackQueue.
 * Returns the marked entity (only if 0x1016 fired) for chained handlers. */
Entity *EntityCollision_FlagAndDispatch(InteractiveDecorEntity *e, u32 event) {
    Entity *r = NULL;
    event &= 0xFFFF;
    if (event == EVT_SET_STATE_FLAG) {
        e->triggerState = 1;
        e->sprite.base.collisionMask = 0;
        r = &e->sprite.base;
    }
    if (event == EVT_ANIM_END) {
        EntityProcessCallbackQueue(&e->sprite.base);
    }
    return r;
}

extern void InterpolateTimedPathPosition(u16 *time, s16 *out, u8 *pathData, s16 duration, s32 unused);

void EntityTick_PathFollowUpdate(TimedPathEntity *e) {
    s16 out[2];
    e->pathTime += 1;
    InterpolateTimedPathPosition(
        &e->pathTime,
        out,
        e->pathData,
        e->pathDuration,
        8
    );
    e->sprite.base.worldX = e->pathOriginX + (u16)out[0];
    e->sprite.base.worldY = e->pathOriginY + (u16)out[1];
}

INCLUDE_ASM("build/cxx", EntityTick_EasedMovementInterpolation); /* src/cxx/pickups_made.cc */

INCLUDE_ASM("build/cxx", InitDecorEntityWithScreenOffset); /* src/cxx/decor_fly.cc */

INCLUDE_ASM("build/cxx", SpawnDecorParticleEffect); /* src/cxx/pickups_made.cc */

/* .data migration (Phase 4): misaligned island; array holds the 2-byte
   alignment pad at 0x8009B240, real table symbol aliased at +2. */
u8 D_8009B240[132] asm("D_8009B240") = {
    0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0xFF, 0xFF,
    0x06, 0x00, 0xFF, 0xFF, 0x0A, 0x00, 0x00, 0x00,
    0x0F, 0x00, 0x02, 0x00, 0x15, 0x00, 0x06, 0x00,
    0x19, 0x00, 0x0D, 0x00, 0x1B, 0x00, 0x18, 0x00,
    0x17, 0x00, 0x24, 0x00, 0x0F, 0x00, 0x2D, 0x00,
    0x03, 0x00, 0x32, 0x00, 0xF6, 0xFF, 0x33, 0x00,
    0xE8, 0xFF, 0x30, 0x00, 0xDB, 0xFF, 0x2B, 0x00,
    0xD0, 0xFF, 0x24, 0x00, 0xC3, 0xFF, 0x1B, 0x00,
    0xBA, 0xFF, 0x11, 0x00, 0xB0, 0xFF, 0x05, 0x00,
    0xA7, 0xFF, 0xFA, 0xFF, 0x9D, 0xFF, 0xEA, 0xFF,
    0x96, 0xFF, 0xDC, 0xFF, 0x8F, 0xFF, 0xCB, 0xFF,
    0x89, 0xFF, 0xBB, 0xFF, 0x85, 0xFF, 0xAB, 0xFF,
    0x82, 0xFF, 0x9B, 0xFF, 0x81, 0xFF, 0x94, 0xFF,
    0x81, 0xFF, 0x8D, 0xFF, 0x80, 0xFF, 0x89, 0xFF,
    0x80, 0xFF, 0x86, 0xFF, 0x80, 0xFF, 0x84, 0xFF,
    0x80, 0xFF, 0x82, 0xFF, 0x80, 0xFF, 0x81, 0xFF,
    0x80, 0xFF, 0x80, 0xFF,
};
asm(".globl D_8009B242\n.set D_8009B242, D_8009B240 + 2\n");

extern void *g_pBlbHeapBase;
extern u8 DECOR_ENTITY_DESTRUCTOR_VTABLE[] asm("D_80010870");
extern u8 DECOR_SIMPLE_ALLOC_VTABLE[] asm("D_80010890");
extern u8 SUPERWILLIE_VTABLE[] asm("D_800106B0");
extern u8 PHOENIX_HAND_VTABLE[] asm("D_80010790");
extern u8 YELLOW_BIRD_VTABLE[] asm("D_80010810");
extern u8 HAMSTER_SHIELD_VTABLE[] asm("D_800106D0");
extern u8 TRANSPARENT_DECOR_VTABLE[] asm("D_800107B0");
extern u8 SCALE_RESET_VTABLE[] asm("D_80010710");
extern u8 SINGLE_FRAME_DECOR_VTABLE[] asm("D_80010730");
extern u8 ICON_1970_VTABLE[] asm("D_800106F0");
extern void FreeEntityNoTeardown_80030cdc(Entity *e, u32 size);
extern void CollisionCheckWrapper(Entity *e, u32 a, u32 b, u32 c);
extern void DecorEntityTickWithOffscreenCheck(Entity *e);
extern void EntitySetState(Entity *e, u32 marker, EntityCallback fn);
extern void SetEntitySpriteId(Entity *e, u32 spriteId, s32 flags);
extern void CheckpointSwampTickCallback(Entity *e);

/* gp_rel sdata: strong initialized defs live in the address-ordered block at the
 * end of this file (sdata-under-split Phase 4). These are forward declarations so
 * the mid-file state machines can reference them. */
extern u32 DECOR_TRIGGERED_STATE_MARKER asm("D_800A59D8");
extern EntityCallback DECOR_TRIGGERED_STATE_CALLBACK asm("D_800A59DC");

extern s32 GetTPage(s32 tp, s32 abr, s32 x, s32 y);
extern u8 GREENBULLET_VTABLE[] asm("D_80010850");
void CollectibleGreenBulletsTickCallback(InteractiveDecorEntity *e);

/* Type-002 green-bullets pickup: sprite hash 0xE8628689, path-following decor
 * shell, collected via CollectibleGreenBulletsTickCallback; builds the GPU
 * tpage from the reserved VRAM rect. (Same shape as the clayball init minus the
 * random colour tint.) */
TimedPathEntity *InitGreenBulletsCollectible(TimedPathEntity *e, DecorSpawnData *data) {
    TripadSlot u;
    s16 m1;
    void (*fn)();
    RenderSpriteObj *spr;
    s32 vx;
    s32 vy;

    InitEntitySprite((Entity *)e, 0xE8628689, 0x3DE, data->x, data->y, 1);
    e->sprite.base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    InitPathFollowingDecorEntity(e, data, 0);
    e->sprite.base.collisionVtable = GREENBULLET_VTABLE;
    do {} while (0);
    fn = (void (*)())CollectibleGreenBulletsTickCallback;
    do {} while (0);
    m1 = -1;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = u.s;
    spr = (RenderSpriteObj *)e->sprite.base.spriteContext;
    vx = spr->vramX;
    vy = spr->vramY;
    spr->tpage = GetTPage(spr->colorMode, 1, vx & ~0x3F, vy & ~0xFF);
    return e;
}

extern u8 CheckEntityBoxCollision(Entity *e, u16 mask);
extern void AddPlayerOrbs(PlayerState *ps, s8 count);
extern void AddGreenBullets(PlayerState *ps, s8 count);
extern void AddPlayerLives(PlayerState *ps, s8 count);
extern void AddPhoenixHands(PlayerState *ps, s8 count);
extern void AddSuperWillies(PlayerState *ps, s8 count);
extern void AddSwirlyQs(PlayerState *ps, s8 count);
extern void InitDecorEntityWithScreenOffset(Entity *e, s32 dx, s32 dy, s32 flag);
extern void PlayEntityPositionSound(Entity *e, u32 soundId);
extern PlayerState *PLAYER_STATE_DATA asm("D_800A597C");

/* Twin of CollectibleClaySingleTickCallback for the swirly-orb pickup
 * variant. Same offscreen-cull + box-collision dispatch shape, but
 * grants a swirly instead of an orb, spawns the VFX at (0x98, 0x16),
 * and uses sound id 0x02847462. */
void CollectibleGreenBulletsTickCallback(InteractiveDecorEntity *e) {
    DecorEntityTickWithOffscreenCheck((Entity *)e);
    if (e->triggerState != 0 ||
        CheckEntityBoxCollision((Entity *)e, 2) != 0) {
        AddGreenBullets(PLAYER_STATE_DATA, 1);
        InitDecorEntityWithScreenOffset((Entity *)e, 0x98, 0x16, 1);
        PlayEntityPositionSound((Entity *)e, FX_PICKUP_BULLET);
    }
}

INCLUDE_ASM("build/cxx", InitDecorEntityWithHUDIcon); /* src/cxx/pickups_made.cc */

extern u8 DECOR_HUD_ICON_INTERMEDIATE_VTABLE[] asm("D_80010830");
extern void RemoveFromRenderList(GameState *gs, void *slot);
extern void DestroyEntityAndFreeMemory(SpriteEntity *e, s32 flags);

/* Destructor for decor entities that own a detached render-list slot at
 * +0x120 (typically allocated by InitDecorEntityWithHUDIcon). Always
 * swaps to the HUD-icon intermediate vtable D_80010830, unconditionally
 * removes the child slot from the render list and frees it, then
 * transitions to DECOR_ENTITY_DESTRUCTOR_VTABLE (D_80010870) for the
 * DestroyEntityAndFreeMemory teardown, and finally frees the wrapper
 * if flags & 1.
 *
 * Match recipe: vtable stores end up in the delay slots of the
 * RemoveFromRenderList and DestroyEntityAndFreeMemory calls (so they
 * run BEFORE each callee), achieved by writing them on the source
 * lines that immediately precede the calls. Same shape as
 * DestroyCompoundEntity but without the NULL-child guard. */
void EntityDestructor_FreeRenderListAt120(DecorChildSlotEntity *e, s32 flags) {
    e->sprite.base.collisionVtable = DECOR_HUD_ICON_INTERMEDIATE_VTABLE;
    RemoveFromRenderList(g_pGameState, e->childSlot);
    FreeFromHeap(g_pBlbHeapBase, (u8 *)e->childSlot, 0, 0);
    e->sprite.base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)e, 0, 0);
    }
}

INCLUDE_ASM("build/cxx", CollectibleOrbTickCallback); /* src/cxx/pickups_made.cc */

INCLUDE_ASM("build/cxx", EntityRenderWithScaledPosition); /* src/cxx/pickups_made.cc */

/* func_8002D978 @ 0x8002D978 (0xAC) — if entity flag +0x124 is set, dispatch
 * g_pGameState's event FSM callback (marker +0x8/0xA, fn +0xC) with eventId 3,
 * arg 0. Same FSM forwarder as DispatchGsEventOnFlag34 but with NO forwarded entity arg.
 * Merged its mis-split dispatch body (bogus TriggerFadeOut symbol, an internal
 * $a3-flowing continuation). SHELVED: the body never reads $a3(e), yet the
 * target keeps a dead `move a3,a0; lbu 0x124(a3)` (relic of the head having
 * been a separate function preserving e across the a0:=g_pGameState load). As
 * one C function cc1 reads the flag straight from $a0 and drops the move (2
 * instrs short) — the dead-value preservation can't be coaxed without shifting
 * the rest of the allocation. */
/* If the flag at +0x124 is set, notify the GameState event FSM
 * (EVT_GAME_NOTIFY, arg 0, srcEntity=e). a3-family dispatch template
 * (see effects.c EntityDespawnIfFlagSet). */
void func_8002D978(Entity *e) {
    GS_NOTIFY_DECLS_T;

    if (*((u8 *)e + 0x124) == 0) {
        return;
    }
    GS_NOTIFY_DISPATCH(0, e);
}

void CollectibleYellowBirdTickCallback(InteractiveDecorEntity *e);

/* Yellow-bird collectible constructor. Same path-following decor shape
 * as InitSuperWillieCollectible, but the entity is set up with the
 * MASK-CLEAR variant of InitEntitySprite (final arg 0 rather than 1)
 * and overrides the collision vtable to the bird-specific D_80010810.
 * The per-frame behaviour lives in CollectibleYellowBirdTickCallback.
 * Sprite id 0xC87CA082, vtable override D_80010810.
 *
 * Match recipe: identical to InitSuperWillieCollectible — TripadSlot
 * for the 0x38 frame plus the two `do {} while (0);` boundaries that
 * pin the callback `la` into $v1 above the marker stores. */
TimedPathEntity *InitYellowBirdCollectible(TimedPathEntity *e, DecorSpawnData *data) {
    TripadSlot u;
    s16 m1;
    void (*fn)();

    InitEntitySprite((Entity *)e, SPR_OBJECT_FLIGHTY_BIRD_FLY, 0x3DE, data->x, data->y, 0);
    e->sprite.base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    InitPathFollowingDecorEntity(e, data, 0);
    e->sprite.base.collisionVtable = YELLOW_BIRD_VTABLE;
    do {} while (0);
    fn = (void (*)())CollectibleYellowBirdTickCallback;
    do {} while (0);
    m1 = -1;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = u.s;
    return e;
}

INCLUDE_ASM("build/cxx", CollectibleYellowBirdTickCallback); /* src/cxx/pickups.cc */

/* InitClayballWithRandomColor @ 0x8002DBDC — type-007 clayball pickup: the
 * orange-ball sprite (CONFIRMED hash 0xB8700CA1) with a random colour tint.
 *   InitEntitySprite(e, 0xB8700CA1, 0x3DE, data->x, data->y, 1);
 *   collisionVtable D_80010870 -> InitPathFollowingDecorEntity -> D_800107F0;
 *   +0x10 = 0x458; tickMarker = CollectibleClaySingleTickCallback;
 *   spr = e->spriteContext; spr->tpage = GetTPage(spr->abr,1, vramX&~0x3F, vramY&~0xFF);
 *   SetAnimationFrameIndex(e, rand()&7);
 *   for each of R/G/B: clamp((s16)(rand()%48 + base - 0x18), 0, 255).
 * SHELVED: hand-matched to the exact instruction count (epilogue aligned); the
 * residual is pure register-coloring + minor scheduling in the 3x rand-tint tail
 * — spriteContext colored v1 (target) vs s0, clamp accumulator a2 vs a0. Blind
 * permuter plateaus (base 1305 -> best 1035, no 0); needs targeted PERM macros on
 * the tint block's coloring. Close C parked in
 * tools/decomp-permuter/nonmatchings/InitClayballWithRandomColor. */
INCLUDE_ASM("build/cxx", InitClayballWithRandomColor); /* src/cxx/pickups_made.cc */

/* Single-hit clay-ball pickup tick. Runs the standard offscreen-cull
 * decor tick first; if the ball has either already been triggered
 * (+0x11D == 1) OR is currently overlapping the player's hit-box
 * (CheckEntityBoxCollision returns true), grants one orb to the player,
 * spawns a tiny VFX decor at (+0x18,+0x16) and plays the pickup sound
 * (0x4A806042).
 *
 * Match recipe: the bnez over CheckEntityBoxCollision short-circuits the
 * box-check when triggerState is already set. Naming variables and
 * keeping the boolean OR shape as `if (a || b)` produces TARGET's
 * branch-on-flag-or-call layout. */
void CollectibleClaySingleTickCallback(InteractiveDecorEntity *e) {
    DecorEntityTickWithOffscreenCheck((Entity *)e);
    if (e->triggerState != 0 ||
        CheckEntityBoxCollision((Entity *)e, 2) != 0) {
        AddPlayerOrbs(PLAYER_STATE_DATA, 1);
        InitDecorEntityWithScreenOffset((Entity *)e, 0x18, 0x16, 1);
        PlayEntityPositionSound((Entity *)e, FX_PICKUP_OBJECT);
    }
}

/* InitCheckpointFlag @ 0x8002DEC0 (0x4CC) — type-009 checkpoint flag.
 * Sprite list D_8009B214 (type-009): {0x91106183, 0x980861A3, 0x880161A7, 0x09406D8A}.
 * Shape: InitEntityWithSprite(e, D_8009B214, 0x3DE, data->x, data->y); path decor
 * shell (vtable D_80010870 -> D_800107D0); positions via subpixel div from the
 * +0x100 spawn ref; tick = CheckpointSwampTickCallback; then runs the move-callback
 * FSM (jalr through the +0x24/+0x28/+0x2C/+0x30 transform slots), a slope-height
 * check (GetSlopeHeightAtSubpixel), and EntitySetState to the checked or unchecked state
 * (D_800A59A8/.. or D_800A59B0/..).
 */
INCLUDE_ASM("build/cxx", InitCheckpointFlag); /* src/cxx/pickups.cc */

INCLUDE_ASM("build/cxx", CheckpointSwampTickCallback); /* src/cxx/checkpoint.cc */

void CheckpointFlagState_Unchecked(Entity *e) {
    PaddedSlotPair slot;
    s16 m1;
    void (*fn)();
    do {} while (0);
    fn = CheckpointSwampTickCallback;
    do {} while (0);
    m1 = -1;
    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = m1;
    slot.s[0].fn = fn;
    *(CallbackSlot *)&e->tickMarker = slot.s[0];
    slot.s[0].markerLo = 0;
    slot.s[0].markerHi = 0;
    slot.s[0].fn = NULL;
    *(CallbackSlot *)&e->eventMarker = slot.s[0];
    SetEntitySpriteId(e, 0x09406D8A, 1);
}

void CheckpointFlagState_Checked(Entity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();
    do {} while (0);
    fn = CheckpointSwampTickCallback;
    do {} while (0);
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->tickMarker = slot.s;
    SetEntitySpriteId(e, 0x980861A3, 1);
}

/* Decor-entity initializer that installs the standard "offscreen tick +
 * flag-and-dispatch collision + queued sprite-active state" trio of
 * callback slots and swaps to sprite 0x880161A7. Three CallbackSlot
 * block-copies bracket a SetEntitySpriteId call; cc1 caches the
 * shared markerHi (-1) in $s0 across the SetEntitySpriteId call
 * because the same scalar `m1` value is reused on both sides.
 *
 * Match recipe: one TripadSlot scratch is reused for all three
 * installs (cc1 reloads sp+0x14 / sp+0x18 each time), and `m1 = -1;`
 * is set ONCE so the value survives the call in a callee-saved reg. */
void CheckpointFlagState_CheckFirst(SpriteEntity *e) {
    TripadSlot u;
    s16 m1;
    void (*fn)(Entity *);

    do {} while (0);
    fn = (void (*)(Entity *))DecorEntityTickWithOffscreenCheck;
    m1 = -1;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->base.tickMarker = u.s;
    fn = (void (*)(Entity *))EntityCollision_FlagAndDispatch;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->base.eventMarker = u.s;
    SetEntitySpriteId((Entity *)e, 0x880161A7, 1);
    fn = (void (*)(Entity *))CheckpointFlagState_Checked;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->queuedStateMarker = u.s;
}

/* Twin of CheckpointFlagState_CheckFirst but selects a different sprite
 * (0x91106183 instead of 0x880161A7). Same triple-slot install
 * pattern, same cached `m1 = -1` reuse across SetEntitySpriteId. */
void CheckpointFlagState_CheckAgain(SpriteEntity *e) {
    TripadSlot u;
    s16 m1;
    void (*fn)(Entity *);

    do {} while (0);
    fn = (void (*)(Entity *))DecorEntityTickWithOffscreenCheck;
    m1 = -1;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->base.tickMarker = u.s;
    fn = (void (*)(Entity *))EntityCollision_FlagAndDispatch;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->base.eventMarker = u.s;
    SetEntitySpriteId((Entity *)e, 0x91106183, 1);
    fn = (void (*)(Entity *))CheckpointFlagState_Checked;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->queuedStateMarker = u.s;
}

void CollectibleExtraLifeTickCallback(PowerupCollectibleEntity *e);

/* Extra-life (1-up) pickup init — the "transparent decor" vtable variant.
 * Twin of InitSwirlyQCollectible (same +0xF6 visibility + spriteContext
 * +0x37 clears) but uses the one-up sprite (SPR_PREFIX_ONE_UP) + vtable
 * override (D_800107B0) and CollectibleExtraLifeTickCallback as the tick
 * (extra-life award). Spawned by EntityType011_ExtraLife_Init.
 *
 * Match recipe: same TripadSlot + dual `do {} while (0);` armor as the
 * other Init*Collectible siblings. */
PowerupCollectibleEntity *InitExtraLifeCollectible(PowerupCollectibleEntity *e, DecorSpawnData *data) {
    TripadSlot u;
    s16 m1;
    void (*fn)();

    InitEntitySprite((Entity *)e, SPR_PREFIX_ONE_UP, 0x3DE, data->x, data->y, 1);
    e->sprite.base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    InitPathFollowingDecorEntity((TimedPathEntity *)e, data, 0);
    e->sprite.base.collisionVtable = TRANSPARENT_DECOR_VTABLE;
    do {} while (0);
    fn = (void (*)())CollectibleExtraLifeTickCallback;
    do {} while (0);
    m1 = -1;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = u.s;
    e->sprite.visibility = 0;
    ((u8 *)e->sprite.base.spriteContext)[0x37] = 0;
    return e;
}

/* Single-hit "extra life" pickup. Twin of CollectibleClaySingleTickCallback
 * but for the 1-up powerup. The collected/box-collision check is
 * identical; on a hit it (a) stamps `labelEntity->collisionMask = 7` to
 * activate the floating "1UP" label sub-entity, (b) awards a life via
 * AddPlayerLives(PLAYER_STATE_DATA, 1), (c) spawns the standard pickup
 * VFX at (0x118, 0xF), and (d) plays sound FX_PICKUP_ONE_UP.
 *
 * Match recipe: keep the collisionMask store on the line BEFORE the
 * award call -- cc1 folds the `sh v0, 0x12(v1)` into the jal's delay
 * slot exactly as TARGET does. */
void CollectibleExtraLifeTickCallback(PowerupCollectibleEntity *e) {
    DecorEntityTickWithOffscreenCheck((Entity *)e);
    if (e->triggerState != 0 ||
        CheckEntityBoxCollision((Entity *)e, 2) != 0) {
        e->labelEntity->collisionMask = 7;
        AddPlayerLives(PLAYER_STATE_DATA, 1);
        InitDecorEntityWithScreenOffset((Entity *)e, 0x118, 0xF, 1);
        PlayEntityPositionSound((Entity *)e, FX_PICKUP_ONE_UP);
    }
}

void CollectiblePhoenixHandTickCallback(PowerupCollectibleEntity *e);

/* Phoenix Hand pickup constructor. Mirrors InitSuperWillieCollectible's
 * shape with two additional 16.16 fixed-point writes at +0x50/+0x54
 * (scaleRender / scaleRender2) preloaded to 0x8000 (= 0.5) so the
 * pickup spawns at half scale before the per-frame tick takes over.
 * Sprite id 0x9158A0F6, vtable override D_80010790, tick
 * CollectiblePhoenixHandTickCallback.
 *
 * Match recipe: same TripadSlot + `do {} while (0);` armor as the
 * SuperWillie twin to pin the `la` of the callback into $v1 above the
 * marker stores. */
PowerupCollectibleEntity *InitPhoenixHandCollectible(PowerupCollectibleEntity *e, DecorSpawnData *data) {
    TripadSlot u;
    s16 m1;
    void (*fn)();

    InitEntitySprite((Entity *)e, 0x9158A0F6, 0x3DE, data->x, data->y, 1);
    e->sprite.base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    InitPathFollowingDecorEntity((TimedPathEntity *)e, data, 0);
    e->sprite.base.collisionVtable = PHOENIX_HAND_VTABLE;
    e->sprite.base.scaleRender = 0x8000;
    e->sprite.base.scaleRender2 = 0x8000;
    do {} while (0);
    fn = (void (*)())CollectiblePhoenixHandTickCallback;
    do {} while (0);
    m1 = -1;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = u.s;
    return e;
}

/* Phoenix Hand pickup -- same shape as CollectibleExtraLifeTickCallback
 * but awards a phoenix hand via AddPhoenixHands, spawns VFX at (0x18,
 * 0xC8) and plays sound FX_PICKUP_PHOENIX. */
void CollectiblePhoenixHandTickCallback(PowerupCollectibleEntity *e) {
    DecorEntityTickWithOffscreenCheck((Entity *)e);
    if (e->triggerState != 0 ||
        CheckEntityBoxCollision((Entity *)e, 2) != 0) {
        e->labelEntity->collisionMask = 7;
        AddPhoenixHands(PLAYER_STATE_DATA, 1);
        InitDecorEntityWithScreenOffset((Entity *)e, 0x18, 0xC8, 1);
        PlayEntityPositionSound((Entity *)e, FX_PICKUP_PHOENIX);
    }
}

/* InitPhartHeadCollectible @ 0x8002EA3C — type-025 phart-head bonus pickup.
 * CONFIRMED hashes: parent sprite 0x8C510186, child HUD-label sprite 0xA9240484.
 * Shape (verified, structurally-correct C compiles):
 *   InitEntitySprite(e, 0x8C510186, 0x3DE, data->x, data->y, 0);
 *   vtable D_80010870 -> InitPathFollowingDecorEntity -> D_80010770;
 *   tickMarker = CollectiblePhartHeadTickCallback;
 *   spr=e->spriteContext; spr->{r,g,b}={0x20,0x60,0x30};
 *   spr->tpage = GetTPage(spr->abr, 3, vramX&~0x3F, vramY&~0xFF);
 *   child = AllocateFromHeap(blbHeap, 0x120, 1, 0);
 *   InitEntitySprite(child, 0xA9240484, 0x3DE, e->[+0x100]->x/y, 0);
 *   vtable D_80010870 -> InitPathFollowingDecorEntity; e->[+0x120]=child;
 *   child->worldX=e->worldX-8; child->worldY=e->worldY-0x10; child->vis=0;
 *   child->tickMarker = EntityUpdateCallback;
 *   cspr=child->spriteContext; cspr->[0x37]=0; cspr->{r,g,b}={0x20,0x60,0x30};
 *   cspr->[0x08]=0x3E0; AddEntityToSortedRenderList(g_pGameState, child). */
INCLUDE_ASM("build/cxx", InitPhartHeadCollectible); /* src/cxx/pickups.cc */

INCLUDE_ASM("build/cxx", CollectiblePhartHeadTickCallback); /* src/cxx/pickups_made.cc */

INCLUDE_ASM("build/cxx", InitUniverseEnemaCollectible); /* src/cxx/pickups_made.cc */

INCLUDE_ASM("build/cxx", CollectibleUniverseEnemaTickCallback); /* src/cxx/pickups_made.cc */

void CollectibleShrinkTickCallback(Entity *e);

/* "100C" trigger-collectible constructor. Same path-following decor
 * shape as the other Init*Collectible siblings; uses sprite 0x08624580,
 * vtable override D_80010730, tick CollectibleShrinkTickCallback.
 * Differs by pre-loading targetX (+0x70) = 1 before the slot install so
 * the per-frame tick sees a non-zero target on its first call (drives
 * the trigger sweep). */
TimedPathEntity *InitShrinkCollectible(TimedPathEntity *e, DecorSpawnData *data) {
    TripadSlot u;
    s16 m1;
    void (*fn)();

    InitEntitySprite((Entity *)e, SPR_PREFIX_SHRINK, 0x3DE, data->x, data->y, 0);
    e->sprite.base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    InitPathFollowingDecorEntity(e, data, 0);
    e->sprite.base.collisionVtable = SINGLE_FRAME_DECOR_VTABLE;
    e->sprite.base.targetX = 1;
    do {} while (0);
    fn = (void (*)())CollectibleShrinkTickCallback;
    do {} while (0);
    m1 = -1;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = u.s;
    return e;
}

INCLUDE_ASM("build/cxx", CollectibleShrinkTickCallback); /* src/cxx/pickups_made.cc */

void CollectibleGrowTickCallback(Entity *e);

/* Twin of InitShrinkCollectible but for the scale-reset pickup
 * variant. Sprite 0x8C30008C, vtable override D_80010710, tick
 * CollectibleGrowTickCallback. Same targetX=1 priming and dual
 * `do {} while (0);` armor. */
TimedPathEntity *InitGrowCollectible(TimedPathEntity *e, DecorSpawnData *data) {
    TripadSlot u;
    s16 m1;
    void (*fn)();

    InitEntitySprite((Entity *)e, SPR_PREFIX_GROW, 0x3DE, data->x, data->y, 0);
    e->sprite.base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    InitPathFollowingDecorEntity(e, data, 0);
    e->sprite.base.collisionVtable = SCALE_RESET_VTABLE;
    e->sprite.base.targetX = 1;
    do {} while (0);
    fn = (void (*)())CollectibleGrowTickCallback;
    do {} while (0);
    m1 = -1;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = u.s;
    return e;
}

INCLUDE_ASM("build/cxx", CollectibleGrowTickCallback); /* src/cxx/pickups_made.cc */

void Collectible1970IconTickCallback(PowerupCollectibleEntity *e);

/* "1970 icon" pickup constructor. Same shape as InitSwirlyQCollectible
 * (visibility/spriteContext[0x37] clears after the slot install) but with
 * sprite 0x88A28194, vtable override D_800106F0, tick
 * Collectible1970IconTickCallback. */
PowerupCollectibleEntity *Init1970IconEntity(PowerupCollectibleEntity *e, DecorSpawnData *data) {
    TripadSlot u;
    s16 m1;
    void (*fn)();

    InitEntitySprite((Entity *)e, 0x88A28194, 0x3DE, data->x, data->y, 1);
    e->sprite.base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    InitPathFollowingDecorEntity((TimedPathEntity *)e, data, 0);
    e->sprite.base.collisionVtable = ICON_1970_VTABLE;
    do {} while (0);
    fn = (void (*)())Collectible1970IconTickCallback;
    do {} while (0);
    m1 = -1;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = u.s;
    e->sprite.visibility = 0;
    ((u8 *)e->sprite.base.spriteContext)[0x37] = 0;
    return e;
}

INCLUDE_ASM("build/cxx", Collectible1970IconTickCallback); /* src/cxx/pickups_made.cc */

void CollectibleSwirlyQTickCallback(PowerupCollectibleEntity *e);

/* Hamster-shield pickup constructor. Mirrors the SuperWillie/PhoenixHand
 * shape (path-following decor, vtable override, tick install) but adds
 * two follow-up state clears so the powerup spawns "visible and
 * unflipped":
 *   - SpriteEntity.visibility (+0xF6) = 0  (0 == visible)
 *   - spriteContext[0x37] = 0              (clears flip/state byte on the
 *                                           render context)
 * Sprite id 0x80E85EA0, vtable override D_800106D0, tick
 * CollectibleSwirlyQTickCallback. */
PowerupCollectibleEntity *InitSwirlyQCollectible(PowerupCollectibleEntity *e, DecorSpawnData *data) {
    TripadSlot u;
    s16 m1;
    void (*fn)();

    InitEntitySprite((Entity *)e, 0x80E85EA0, 0x3DE, data->x, data->y, 1);
    e->sprite.base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    InitPathFollowingDecorEntity((TimedPathEntity *)e, data, 0);
    e->sprite.base.collisionVtable = HAMSTER_SHIELD_VTABLE;
    do {} while (0);
    fn = (void (*)())CollectibleSwirlyQTickCallback;
    do {} while (0);
    m1 = -1;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = u.s;
    e->sprite.visibility = 0;
    ((u8 *)e->sprite.base.spriteContext)[0x37] = 0;
    return e;
}

/* Swirly Q pickup (sprite SQ_OBJECT_CURLY_BONUS_EXIT) -- variant of the
 * PowerupCollectible shape. AddSwirlyQs raises both swirly_q_count and
 * total_swirly_qs. On the third Swirly Q it plays 0xC2906565; otherwise the
 * normal pickup sound 0x42906465 (FX_PICKUP_CURLY).
 *
 * Match recipe: the (cond ? a : b) ternary in the call argument lets
 * cc1 schedule the lui-of-the-default before the comparison and stick
 * the ori-of-the-default into the bne delay slot, exactly mirroring
 * TARGET's split lui/ori. */
void CollectibleSwirlyQTickCallback(PowerupCollectibleEntity *e) {
    DecorEntityTickWithOffscreenCheck((Entity *)e);
    if (e->triggerState != 0 ||
        CheckEntityBoxCollision((Entity *)e, 2) != 0) {
        e->labelEntity->collisionMask = 7;
        AddSwirlyQs(PLAYER_STATE_DATA, 1);
        InitDecorEntityWithScreenOffset((Entity *)e, 0xD0, 0x1C, 1);
        PlayEntityPositionSound((Entity *)e,
            (PLAYER_STATE_DATA->swirly_q_count == 3) ? FX_PICKUP_CURLY_03 : FX_PICKUP_CURLY);
    }
}

void CollectibleSuperWillieTickCallback(PowerupCollectibleEntity *e);

/* Super Willie pickup constructor. Builds the +0x100 path-following decor
 * shape (sprite id 0x902C0002, z=0x3DE), routes it through the shared
 * PATH_DECOR vtable + InitPathFollowingDecorEntity, then overrides the
 * collision vtable to the Super-Willie-specific D_800106B0 and installs
 * CollectibleSuperWillieTickCallback as the per-frame tick. Twin of the
 * other powerup-collectible Inits (PhoenixHand/HamsterShield) but with
 * no extra +0x50/+0x54/+0xF6 state writes — the pickup behaviour lives
 * entirely in the tick callback.
 *
 * Match recipe: TripadSlot pins the 0x38 frame (slot at sp+0x1C with
 * 4-byte pads either side); the named `fn`/`m1` locals + the explicit
 * `e->...collisionVtable = D_80010870` BEFORE the
 * InitPathFollowingDecorEntity call let cc1 fold the matching vtable
 * `sw $v0, 0x18($s1)` into the jal's delay slot, then re-emit the
 * D_800106B0 store as a standalone op in the post-call sequence. */
PowerupCollectibleEntity *InitSuperWillieCollectible(PowerupCollectibleEntity *e, DecorSpawnData *data) {
    TripadSlot u;
    s16 m1;
    void (*fn)();

    InitEntitySprite((Entity *)e, SPR_PREFIX_WILLIE, 0x3DE, data->x, data->y, 1);
    e->sprite.base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    InitPathFollowingDecorEntity((TimedPathEntity *)e, data, 0);
    e->sprite.base.collisionVtable = SUPERWILLIE_VTABLE;
    do {} while (0);
    fn = (void (*)())CollectibleSuperWillieTickCallback;
    do {} while (0);
    m1 = -1;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.tickMarker = u.s;
    return e;
}

/* Super Willie pickup -- same shape as CollectibleExtraLifeTickCallback
 * but awards a super willie via AddSuperWillies, spawns VFX at (0x118,
 * 0x88) and plays sound FX_PICKUP_SUPER_WILLIE. */
void CollectibleSuperWillieTickCallback(PowerupCollectibleEntity *e) {
    DecorEntityTickWithOffscreenCheck((Entity *)e);
    if (e->triggerState != 0 ||
        CheckEntityBoxCollision((Entity *)e, 2) != 0) {
        e->labelEntity->collisionMask = 7;
        AddSuperWillies(PLAYER_STATE_DATA, 1);
        InitDecorEntityWithScreenOffset((Entity *)e, 0x118, 0x88, 1);
        PlayEntityPositionSound((Entity *)e, FX_PICKUP_SUPER_WILLIE);
    }
}
extern void CollectibleHamsterTickCallback(Entity *e);
extern s32 rand(void);

/* gp_rel sdata (marker, callback) state pair installed by InitHamsterCollectible
 * -- marker is 0xFFFF0000 (direct call) and the callback is DecorSetRandomTimer.
 * Strong defs are in the end-of-file block (Phase 4); these are forward decls. */
extern u32 DECOR_RANDOM_TIMER_STATE_MARKER asm("D_800A59C8");
extern EntityCallback DECOR_RANDOM_TIMER_STATE_CALLBACK asm("D_800A59CC");

INCLUDE_ASM("build/cxx", InitHamsterCollectible); /* src/cxx/pickups.cc */

INCLUDE_ASM("build/cxx", CollectibleHamsterTickCallback); /* src/cxx/pickups_made.cc */

/* Re-arms the random-tick countdown (+0x120 = randomTimer) to
 * (rand() & 0x7F) + 0x30 frames (0x30..0xAF), switches sprite to
 * 0xA9228088, and re-installs EntityCollisionHandler_SpecialTrigger as
 * the collision/event handler on the +0x08 slot. Used as a re-entry
 * tick for animated decor whose state flips back to "idle" after each
 * random interval. */
void DecorSetRandomTimer(DecorRandomTimerEntity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();

    e->randomTimer = (rand() & 0x7F) + 0x30;
    SetEntitySpriteId((Entity *)e, SPR_PREFIX_HAMSTER, 1);
    fn = (void (*)(Entity *))EntityCollisionHandler_SpecialTrigger;
    do {} while (0);
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.eventMarker = slot.s;
}

/* One-shot setup for an animated decor that fires on a random timer:
 * switches sprite to 0x093080C8, installs EntityCollision_FlagAndDispatch
 * on the +0x08 event slot, and queues DecorSetRandomTimer on the +0x98
 * queued-state slot so the timer arms on the next callback dispatch. */
void DecorStartWithRandomTimer(DecorRandomTimerEntity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();

    SetEntitySpriteId((Entity *)e, 0x093080C8, 1);
    fn = (void (*)(Entity *))EntityCollision_FlagAndDispatch;
    do {} while (0);
    m1 = -1;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.base.eventMarker = slot.s;
    fn = (void (*)())DecorSetRandomTimer;
    slot.s.markerLo = 0;
    slot.s.markerHi = m1;
    slot.s.fn = fn;
    *(CallbackSlot *)&e->sprite.queuedStateMarker = slot.s;
}

INCLUDE_ASM("build/cxx", InitInteractiveDecorEntity); /* src/cxx/pickups_made.cc */

void DecorEntityTickWithCollision(InteractiveDecorEntity *e) {
    CollisionCheckWrapper((Entity *)e, 2, EVT_DAMAGE, 2);
    DecorEntityTickWithOffscreenCheck((Entity *)e);
    if (e->triggerState != 0) {
        EntitySetState((Entity *)e, DECOR_TRIGGERED_STATE_MARKER, DECOR_TRIGGERED_STATE_CALLBACK);
    }
}

extern void SpawnEntityOrTriggerZone(Entity *e);

INCLUDE_ASM("build/cxx", DecorEntityCollisionHandler); /* src/cxx/pickups.cc */

INCLUDE_ASM("build/cxx", DecorEntityCollisionHandlerExt); /* src/cxx/pickups.cc */

extern void DecorEntityCollisionHandlerExt(Entity *e);
extern void DecorEntityDestroyWithParticles(Entity *e);

/* Plays a positional sound (0x40023E30) then installs the standard
 * three-callback decor animation set: offscreen-cull tick at +0x00,
 * the extended collision handler at +0x08, sprite 0xBB781481, and
 * a queued destroy-with-particles callback at +0x98.
 *
 * Match recipe: same shape as CheckpointFlagState_CheckFirst but with a leading
 * PlayEntityPositionSound call. cc1 schedules `sw s0` into the call's
 * delay slot, then emits the first slot install. No `do {} while (0);`
 * armor needed since the function call provides a basic-block boundary
 * for the prologue scheduler. */
void DecorPlaySoundAndAnimate(SpriteEntity *e) {
    TripadSlot u;
    s16 m1;
    void (*fn)(Entity *);

    PlayEntityPositionSound((Entity *)e, 0x40023E30);
    fn = (void (*)(Entity *))DecorEntityTickWithOffscreenCheck;
    m1 = -1;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->base.tickMarker = u.s;
    fn = (void (*)(Entity *))DecorEntityCollisionHandlerExt;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->base.eventMarker = u.s;
    SetEntitySpriteId((Entity *)e, SPR_OBJECT_BALL_COLLECT_BURST, 1);
    fn = (void (*)(Entity *))DecorEntityDestroyWithParticles;
    u.s.markerLo = 0;
    u.s.markerHi = m1;
    u.s.fn = fn;
    *(CallbackSlot *)&e->queuedStateMarker = u.s;
}

INCLUDE_ASM("build/cxx", DecorEntityDestroyWithParticles); /* src/cxx/pickups.cc */

INCLUDE_ASM("build/cxx", SpawnEntityOrTriggerZone); /* src/cxx/item_box.cc */

INCLUDE_ASM("build/cxx", InitEntityType0x3DE); /* src/cxx/pickups_made.cc */

INCLUDE_ASM("build/cxx", DecorEntitySpawnExplosionPieces); /* src/cxx/decor_break.cc */

void EntityDestructor_Vtable0x80010870_A(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_VtableAndHeapFree(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Vtable0x80010870_B(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Vtable0x80010870_C(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Vtable0x80010870_D(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Vtable0x80010870_E(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Vtable0x80010870_F(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Vtable0x80010870_G(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Vtable0x80010870_H(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Vtable0x80010870_I(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Vtable0x80010870_J(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Vtable0x80010870_K(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Vtable0x80010870_L(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Vtable0x80010870_M(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Vtable0x80010870_N(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Vtable0x80010870_O(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_Vtable0x80010870_P(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = DECOR_ENTITY_DESTRUCTOR_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void func_80030C98(void) {
}

void func_80030CA0(void) {
}

void EntityDestructor_Vtable0x80010870_Q(Entity *entity, u32 flag) {
    entity->collisionVtable = DECOR_SIMPLE_ALLOC_VTABLE;
    if (flag & 1) {
        FreeEntityNoTeardown_80030cdc(entity, 0x1C);
    }
}

void FreeEntityNoTeardown_80030cdc(Entity *e, u32 size) {
    FreeFromHeap(g_pBlbHeapBase, (u8 *)e, 0, 0);
}

/* pickups .sdata (0x800A59A8..0x800A59E8): the decor state-descriptor table --
 * seven {marker=0xFFFF0000, callback} pairs consumed by the pickups init /
 * tick / collision handlers, followed by an "END2" sentinel and pad word.
 * Migrated from the pooled asm sdata blob (sdata-under-split Phase 4). Defined in
 * address order (cc1 emits initialized .sdata in declaration order). The exact
 * D_ symbol names are preserved via asm() for the unmatched asm consumers; two
 * pairs also carry their friendly names (forward-declared above) for the matched
 * C code. Callbacks with non-Entity* signatures are cast to EntityCallback. */
u32 D_800A59A8 asm("D_800A59A8") = 0xFFFF0000;
EntityCallback D_800A59AC asm("D_800A59AC") = CheckpointFlagState_Checked;
u32 D_800A59B0 asm("D_800A59B0") = 0xFFFF0000;
EntityCallback D_800A59B4 asm("D_800A59B4") = CheckpointFlagState_Unchecked;
u32 D_800A59B8 asm("D_800A59B8") = 0xFFFF0000;
EntityCallback D_800A59BC asm("D_800A59BC") = (EntityCallback)CheckpointFlagState_CheckAgain;
u32 D_800A59C0 asm("D_800A59C0") = 0xFFFF0000;
EntityCallback D_800A59C4 asm("D_800A59C4") = (EntityCallback)CheckpointFlagState_CheckFirst;
u32 DECOR_RANDOM_TIMER_STATE_MARKER asm("D_800A59C8") = 0xFFFF0000;
EntityCallback DECOR_RANDOM_TIMER_STATE_CALLBACK asm("D_800A59CC") = (EntityCallback)DecorSetRandomTimer;
u32 D_800A59D0 asm("D_800A59D0") = 0xFFFF0000;
EntityCallback D_800A59D4 asm("D_800A59D4") = (EntityCallback)DecorStartWithRandomTimer;
u32 DECOR_TRIGGERED_STATE_MARKER asm("D_800A59D8") = 0xFFFF0000;
EntityCallback DECOR_TRIGGERED_STATE_CALLBACK asm("D_800A59DC") = (EntityCallback)DecorPlaySoundAndAnimate;

/* Migrated from .data blob: pickups/decor explosion-piece tables
 * (D_8009B2C4 2B + D_8009B2C6 218B grouped; 4-aligned anchor). */
/* group island: 0-byte pad at 0x8009B2C4, 2 aliased symbol(s); anchor D_8009B2C4 (220B). */
u8 D_8009B2C4[220] asm("D_8009B2C4") = {
    0xFA, 0xFF, 0xFE, 0xFF, 0x02, 0x00, 0x06, 0x00,
    0x07, 0x00, 0xFA, 0xFF, 0x17, 0x00, 0xFD, 0xFF,
    0x19, 0x00, 0x07, 0x00, 0x00, 0x83, 0x1D, 0x08,
    0x00, 0x83, 0x1D, 0x08, 0x00, 0x83, 0x18, 0x08,
    0x00, 0x83, 0x1E, 0x08, 0x00, 0x83, 0x1E, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x02, 0x83, 0x1C, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x00, 0x83, 0x14, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x00, 0x83, 0x1D, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x00, 0x83, 0x18, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x00, 0x83, 0x1D, 0x08,
    0x00, 0x83, 0x1D, 0x08, 0x00, 0x83, 0x14, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x02, 0x83, 0x1C, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x00, 0x83, 0x18, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x00, 0x83, 0x1D, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x00, 0x83, 0x18, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x00, 0x83, 0x1D, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x02, 0x83, 0x1C, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x02, 0x83, 0x1C, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x02, 0x83, 0x1C, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x02, 0x83, 0x1C, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x02, 0x83, 0x1C, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x02, 0x83, 0x1C, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x02, 0x83, 0x1C, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x02, 0x83, 0x1C, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x02, 0x83, 0x1C, 0x08,
    0x02, 0x83, 0x1C, 0x08, 0x00, 0x83, 0x0C, 0x08,
    0x00, 0x83, 0x3C, 0x08, 0x00, 0x83, 0x5C, 0x08,
    0x0A, 0x00, 0x08, 0x85,
};
asm(".globl D_8009B2C6\n.set D_8009B2C6, D_8009B2C4 + 2\n");
