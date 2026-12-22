#include "common.h"
#include "Game/anim_frame_events.h"
#include "Game/asset_ids.h"
#include "functions.h"
#include "Game/entity_events.h"
#include "Game/callback_slot.h"
#include "Game/fsm_dispatch.h"
#include "Game/enemy_entities.h"
#include "globals.h"

/* -----------------------------------------------------------------------------
 * Local helpers for the FSM callback-slot install/clear pattern.
 *
 * The engine stores each callback as an 8-byte {markerLo, markerHi, fn} slot
 * scattered through the Entity struct (see include/Game/callback_slot.h).
 * cc1 2.7.2 -O2 emits the install/copy sequence cleanly when the slot is
 * built on the stack and assigned through a scratch local — these macros
 * wrap that boilerplate.
 *
 * Preferred matching idiom (see docs/compiler-quirks.md Quirk 6k):
 *   PaddedSlotPair slot;        (* or PadSlot for the 0x28-frame variant *)
 *   s16  m1;
 *   void (*fn)();
 *   ... preamble (callees, vtable, sprite-table stores) ...
 *   do {} while (0);   // @hack BB boundary - pins scheduler
 *   fn = MyTickFn;     // fn-first vs m1-first is per-function; check fdiff
 *   m1 = -1;
 *   SLOT_STORE(slot.s[0], e->tickMarker,  m1, fn);
 *   fn = MyEventFn;
 *   SLOT_STORE(slot.s[0], e->eventMarker, m1, fn);
 *
 * `do {} while (0);` is a zero-instruction basic-block boundary that cc1's
 * sched1 obeys — it replaces the older `__asm__ volatile("" ::: "memory");`
 * + per-fn `__asm__ volatile("" : "=r"(fn) : "0"(fn));` armor for nearly
 * all multi-slot installers. The named `m1`/`fn` locals still drive register
 * coloring (Quirk 6b: fn -> $v1, -1 -> $v0).
 *
 * Single-slot tail installers (e.g. FlyingBirdState_Fly) need TWO boundaries:
 * one before `fn = ...;` (pins `sw ra`) and one between `fn` and the slot
 * stores (pins fn coloring).
 *
 * Cases still using the explicit `__asm__ volatile` fn-barrier:
 *   - rand-conditional fn pointers (JumpMonkeyState_Jump, etc.)
 *   - register-asm sprite-id patterns (EatMonkeyState_Run)
 *   - pointer-coalesce barriers (Quirk 6i, e.g. InitScrollingLayerEntity)
 * -------------------------------------------------------------------------- */
#define SLOT_CLEAR(scratch, dest_field) ( \
    (scratch).markerLo = 0, \
    (scratch).markerHi = 0, \
    (scratch).fn = NULL, \
    *(CallbackSlot *)&(dest_field) = (scratch) \
)

#define SLOT_STORE(scratch, dest_field, m1_val, fn_val) ( \
    (scratch).markerLo = 0, \
    (scratch).markerHi = (m1_val), \
    (scratch).fn = (fn_val), \
    *(CallbackSlot *)&(dest_field) = (scratch) \
)

extern void *g_pBlbHeapBase;
extern void UpdateEntitySoundPanning(Entity *e, u32 sound);
extern void CollectibleTickFinnMode(Entity *e);
extern s32 EntityEventHandlerIdle(Entity *e, u16 event, u32 arg2, u32 arg3);
extern s32 EntityEventHandlerWalk(Entity *e, u16 event, u32 arg2, u32 arg3);
extern void *ALT_PATH_FOLLOWING_ENTITY_VTABLE asm("D_800111E8");
extern void *ENEMY_ENTITY_VTABLE asm("D_80011228");
extern void *ENEMY_FREE_ONLY_ENTITY_VTABLE asm("D_80011248");
extern void SetEntitySpriteId(Entity *e, u32 spriteId, s32 flags);
extern void ApplyAnimationPositionOffsets(Entity *e);
typedef struct { s16 x, y; } ParticlePosition;
#ifdef TARGET_PC
/* The port takes the PSX argument register as a packed word. */
#define PARTICLE_POSITION(p) ((u16)(p).x | ((u32)(p).y << 16))
extern Entity *InitParticleEntity(Entity *mem, u32 spriteId, u32 packedXY, u8 facing, s32 scaleRender, s32 arg5, s32 arg6);
#else
#define PARTICLE_POSITION(p) (p)
extern Entity *InitParticleEntity(Entity *mem, u32 spriteId, ParticlePosition pos, u8 facing, s32 scaleRender, s32 arg5, s32 arg6);
#endif
extern void SetEntityFacingDirection(Entity *e, s32 dir);
void FreeEntityNoTeardown_80046d28(Entity *e, u32 size);
void StartAnimationSequence(SpriteEntity *entity, s32 animData, s16 startFrame);
extern u16 CalcEntityYFromTileHeight(Entity *e, u32 tile, s16 x, s16 y);

/* Both receivers use the event slot at +8. Unlike GS_NOTIFY_DISPATCH,
 * an empty slot skips just this notification, not the rest of removal. */
#define JUMP_NOTIFY(receiver, event, argReg, fnReg) do {                       \
    Entity *dst = (Entity *)(receiver);                                       \
    FSM_REG(GsNotifyCB, fn, "$8");                                            \
    FSM_REG(GsNotifyCB, ft, fnReg);                                           \
    FSM_REG(s32, slotArg, argReg);                                            \
    s32 adj, lo, wide;                                                        \
    s16 t, s, m = ((s16 *)&dst->eventMarker)[1];                              \
    if (m) {                                                                  \
        t = m;                                                                \
        FSM_RELAY(s, t);                                                      \
        if (m > 0) {                                                          \
            GsNotifySlot *base =                                              \
                *(GsNotifySlot **)((u8 *)dst + *(s16 *)&dst->eventCallback);  \
            slotArg = base[m - 1].arg;                                        \
            ft = base[m - 1].fn;                                              \
            FSM_RELAY(fn, ft);                                                \
            wide = slotArg;                                                   \
        } else {                                                              \
            fn = (GsNotifyCB)dst->eventCallback;                              \
        }                                                                     \
        lo = *(s16 *)&dst->eventMarker;                                       \
        adj = s > 0 ? (s16)wide + lo : lo;                                    \
        fn((u8 *)dst + adj, event, 0, e);                                     \
    }                                                                         \
} while (0)
#undef JUMP_NOTIFY
#undef PARTICLE_POSITION

void SetEntityFacingDirection(Entity *e, s32 dir);

INCLUDE_ASM("build/cxx", InitFloatingPlatformEntity); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", CollectibleScaledTickCallback); /* src/cxx/breakables.cc */

s32 EntityEventHandlerWalkWithTimer(EnemyTimerStateEntity *e, u32 event, u32 arg2, u32 arg3) {
    s32 result;
    u32 maskedEvent = event & 0xFFFF;
    result = EntityEventHandlerWalk((Entity *)e, maskedEvent, arg2, arg3);
    if (maskedEvent == EVT_ANIM_END) {
        if (e->stateDelay != 0) {
            e->stateDelay -= 1;
            if (e->stateDelay == 0) {
                EntityProcessCallbackQueue((Entity *)e);
            }
        }
    }
    return result;
}

/* Two-probe ground snap: after applying the animation's position offsets,
 * sample the tile just above (worldY-7) and just below (worldY+2) the entity.
 * The first probe that reports a solid ground tile (nonzero, < 0x3C) settles
 * the entity's worldY onto that tile's slope height. */
void EntityGroundSnapMovementCallback(Entity *e) {
    u8 tile;

    ApplyAnimationPositionOffsets(e);
    tile = EntityApplyMovementCallbacks(e, e->worldX, (s16)(e->worldY - 7));
    if (tile != 0 && tile < 0x3C) {
        e->worldY = CalcEntityYFromTileHeight(e, tile, e->worldX,
                                              (s16)(e->worldY - 7));
        return;
    }
    tile = EntityApplyMovementCallbacks(e, e->worldX, (s16)(e->worldY + 2));
    if (tile != 0 && tile < 0x3C) {
        e->worldY = CalcEntityYFromTileHeight(e, tile, e->worldX,
                                              (s16)(e->worldY + 2));
    }
}

extern void CollectibleScaledTickCallback(Entity *e);

void SmallBirdState_Idle(Entity *e) {
    PaddedSlotPair slot;
    s16 m1;
    void (*fn)();

    SLOT_CLEAR(slot.s[0], e->renderMarker);
    fn = (void (*)())CollectibleScaledTickCallback;
    m1 = -1;
    SLOT_STORE(slot.s[0], e->tickMarker, m1, fn);
    fn = EntityEventHandlerIdle;
    SLOT_STORE(slot.s[0], e->eventMarker, m1, fn);
    SetEntitySpriteId(e, SPR_SMALL_BIRD_RUN_IDLE_01, 1);
}

INCLUDE_ASM("build/cxx", SmallBirdState_Turn); /* src/cxx/objects_made.cc */

extern u8 ITEM_REVEAL_ANIM_SEQUENCE_7_FRAME_DATA[] asm("D_8009B7A4");
extern u8 ITEM_REVEAL_ANIM_SEQUENCE_13_FRAME_DATA[] asm("D_8009B7DC");

void SmallBirdState_RunDelay1(EnemyTimerStateEntity *e) {
    e->stateDelay = 1;
    SmallBirdState_Run((Entity *)e);
}

void SmallBirdState_RunDelay2(EnemyTimerStateEntity *e) {
    e->stateDelay = 2;
    SmallBirdState_Run((Entity *)e);
}

void SmallBirdState_RunDelay3(EnemyTimerStateEntity *e) {
    e->stateDelay = 3;
    SmallBirdState_Run((Entity *)e);
}

extern void EntityGroundSnapMovementCallback();

/* Small-bird state: run (SQ_SMALL_BIRD_RUN_01), snapping to the ground. */
void SmallBirdState_Run(Entity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();

    do {} while (0);
    fn = EntityGroundSnapMovementCallback;
    m1 = -1;
    SLOT_STORE(slot.s, e->renderMarker, m1, fn);
    fn = CollectibleScaledTickCallback;
    SLOT_STORE(slot.s, e->tickMarker, m1, fn);
    fn = EntityEventHandlerWalkWithTimer;
    SLOT_STORE(slot.s, e->eventMarker, m1, fn);
    SetEntitySpriteId(e, SPR_SMALL_BIRD_RUN_01, 1);
}

void StartAnimSequence7Frames(SpriteEntity *e) {
    StartAnimationSequence(e, (s32)ITEM_REVEAL_ANIM_SEQUENCE_7_FRAME_DATA, 7);
}

void StartAnimSequence13Frames(SpriteEntity *e) {
    StartAnimationSequence(e, (s32)ITEM_REVEAL_ANIM_SEQUENCE_13_FRAME_DATA, 13);
}

INCLUDE_ASM("build/cxx", InitFlyingBird); /* src/cxx/objects_made.cc */

void SoundEntityDestroyCallback(SoundPanningEntity *e, u32 flags) {
    e->sprite.base.collisionVtable = &ALT_PATH_FOLLOWING_ENTITY_VTABLE;
    StopSPUVoice(e->soundId);
    e->sprite.base.collisionVtable = &ENEMY_ENTITY_VTABLE;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

void FinnModeCollectibleTickCallback(SoundPanningEntity *e) {
    UpdateEntitySoundPanning((Entity *)e, e->soundId);
    CollectibleTickFinnMode((Entity *)e);
}

INCLUDE_ASM("build/cxx", EnemyPathFollowWithFacingFlip); /* src/cxx/objects_made.cc */

void FlyingBirdState_Fly(Entity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();
    do {} while (0);
    fn = EntityEventHandlerWalk;
    do {} while (0);
    m1 = -1;
    SLOT_STORE(slot.s, e->eventMarker, m1, fn);
    SetEntitySpriteId(e, SPR_SMALL_BIRD_FLY_01, 1);
}

void FlyingBirdState_Turn(Entity *e) {
    TripadSlot slot;
    void (*fn)();
    s16 m1;
    Entity *entity = e;
    SpriteEntity *spriteEntity = (SpriteEntity *)entity;
    SetEntityFacingDirection(entity, 2);
    fn = EntityEventHandlerIdle;
    m1 = -1;
    /* @hack: SLOT_STORE routes the scratch-build + struct-value-store through the macro so the marker/fn write order matches the original codegen; see memories/repo/decomp-patterns.md. */
    SLOT_STORE(slot.s, entity->eventMarker, m1, fn);
    SetEntitySpriteId(entity, SPR_SMALL_BIRD_FLY_TURN_01, 1);
    fn = FlyingBirdState_Fly;
    SLOT_STORE(slot.s, spriteEntity->queuedStateMarker, m1, fn);
}

void EnemyDestroyCallback_0x80011228(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &ENEMY_ENTITY_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, entity, 0, 0);
    }
}

void EntityDestroyCallback_Vt80011228(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &ENEMY_ENTITY_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, entity, 0, 0);
    }
}

void NopStub_80046ce4(void) {
}

void NopStub_80046cec(void) {
}

void EntityDestroyCallback_Vt80011248(Entity *entity, u32 flag) {
    entity->collisionVtable = &ENEMY_FREE_ONLY_ENTITY_VTABLE;
    if (flag & 1) {
        FreeEntityNoTeardown_80046d28(entity, 0x1C);
    }
}

void FreeEntityNoTeardown_80046d28(Entity *e, u32 size) {
    FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
}
u32 D_800A5B30[2] asm("D_800A5B30") = {0x32444E45, 0x00000000};
u32 D_800A5B38 asm("D_800A5B38") = 0xFFFF0000;
EntityCallback D_800A5B3C asm("D_800A5B3C") = (EntityCallback)StartAnimSequence13Frames;
u32 D_800A5B40 asm("D_800A5B40") = 0xFFFF0000;
EntityCallback D_800A5B44 asm("D_800A5B44") = (EntityCallback)StartAnimSequence7Frames;
u32 D_800A5B48 asm("D_800A5B48") = 0xFFFF0000;
EntityCallback D_800A5B4C asm("D_800A5B4C") = (EntityCallback)FlyingBirdState_Fly;
u32 D_800A5B50 asm("D_800A5B50") = 0xFFFF0000;
EntityCallback D_800A5B54 asm("D_800A5B54") = (EntityCallback)FlyingBirdState_Turn;
