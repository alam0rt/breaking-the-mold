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

extern u8 IsEntityOffScreen(Entity *e);
extern u8 IsEntityOffScreen_EntityLoop(GameState *gs, Entity *e);

typedef void (*GsCullNotifyCB)(void *dst, s16 eventId, s32 arg, void *src);
typedef struct { s32 arg; GsCullNotifyCB fn; } GsCullNotifySlot;

extern void *g_pBlbHeapBase;
extern void CheckAndDisableSpawnDataOffscreen(OffscreenCullEntity *entity);
extern void CollisionCheckWrapper(Entity *e, s32 a, s32 b, s32 c);
extern void CheckAndDisableChildEntityOffscreen(OffscreenCullEntity *e);
extern void CheckAndDisableSpawnRefOffscreen(OffscreenCullEntity *e);
extern void EntityOffScreenChildCleanup(OffscreenCullEntity *e);
extern void SetAnimationTargetFrameIndex(Entity *e, s32 id);
extern void EntitySetRenderFlags(Entity *e, u32 flags);
extern s32 GetTPage(s32 tp, s32 abr, s32 x, s32 y);
extern Entity *InitEntitySprite(Entity *entity, u32 spriteId, s32 z, s16 x, s16 y, s32 flags);
extern void *CAMERA_TRACKING_ENTITY_VTABLE asm("D_80011048");
extern void *INDEXED_SPRITE_ENTITY_VTABLE asm("D_80011068");
extern void *CAMERA_HELPER_ENTITY_VTABLE asm("D_80011088");
extern void *TRIGGER_ZONE_ENTITY_VTABLE asm("D_800110A8");
extern void *SWITCH_BLOCK_ENTITY_VTABLE asm("D_800110E8");
extern void *SCALED_MOVING_ENTITY_VTABLE asm("D_80011108");
extern void *BOUNCABLE_CLAY_ENTITY_VTABLE asm("D_80011128");
extern void *DIRECTIONAL_SCALED_ENTITY_VTABLE asm("D_80011148");
extern void *SCALED_PLATFORM_ENTITY_VTABLE asm("D_80011168");
extern void *ALT_COLLECTIBLE_ENTITY_VTABLE asm("D_80011188");
extern void *CHECKPOINT_ENTITY_VTABLE asm("D_800111A8");
extern void *ENTITY_FREE_ONLY_VTABLE asm("D_800111C8");

extern void RemoveEntityFromAllLists(GameState *gs, s32 idx);
extern void EntitySetState(Entity *e, u32 marker, EntityCallback fn);
extern void SetEntitySpriteId(Entity *e, u32 spriteId, s32 flags);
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
extern void SetAnimationLoopFrame(Entity *e, u32 frame);
void EntityUpdateWithCollisionWrapper(Entity *e);
void FreeEntityNoTeardown_80045eb4(Entity *e, u32 size);
void EntityTimedStateSwitchTick(Entity *e);
void EntityUpdateWithCollisionOffscreen(Entity *e);
void EntityConditionalActivateTick();
void PlatformTimerTickCallback();
extern u32 PLATFORM_ACTIVATE_BY_FRAME_STATE_MARKER asm("D_800A5AE8");
extern EntityCallback PLATFORM_ACTIVATE_BY_FRAME_STATE_CALLBACK asm("D_800A5AEC");
extern u32 HAZARD_TIMER_EXPIRED_STATE_MARKER asm("D_800A5B08");
extern EntityCallback HAZARD_TIMER_EXPIRED_STATE_CALLBACK asm("D_800A5B0C");
extern u32 HAZARD_READY_STATE_MARKER asm("D_800A5B10");
extern EntityCallback HAZARD_READY_STATE_CALLBACK asm("D_800A5B14");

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

INCLUDE_ASM("build/cxx", InitTextBoxEntity); /* src/cxx/objects_made.cc */

void DestroyEntityWithChildRemoval(Entity *e, u32 flags) {
    EntityWithChild104 *child = (EntityWithChild104 *)e;
    e->collisionVtable = &CHECKPOINT_ENTITY_VTABLE;
    RemoveEntityFromAllLists(g_pGameState, child->childEntityId);
    child->childEntityId = 0;
    DestroyEntityAndFreeMemory((SpriteEntity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

INCLUDE_ASM("build/cxx", TextBoxTickCallback); /* src/cxx/bobbing.cc */

Entity *InitFireBall(Entity *e, u8 *spawn) {
    CollectibleSpawnData *spawnData = (CollectibleSpawnData *)spawn;
    PadSlot slot;
    s16 m1;
    void (*fn)();
    u8 *sprite;

    InitEntitySprite(e, 0x88210498, 0x3CA, spawnData->x, spawnData->y - 1, 0);
    e->collisionVtable = &ALT_COLLECTIBLE_ENTITY_VTABLE;
    e->allocSize = 0x384;
    ((PlatformActivationRefEntity *)e)->spawn = (PlatformActivationSpawnRef *)spawn;
    do {} while (0);
    fn = EntityTimedStateSwitchTick;
    do {} while (0);
    m1 = -1;
    /* @hack: SLOT_STORE routes the scratch-build + struct-value-store through the macro so the marker/fn write order matches the original codegen; see memories/repo/decomp-patterns.md. */
    SLOT_STORE(slot.s, e->tickMarker, m1, fn);
    SetEntitySpriteId(e, 0x88210498, 1);
    SetAnimationTargetFrameIndex(e, 0);
    EntitySetRenderFlags(e, 0);
    {
        register s32 abr PSX_REG("$5");
        SpriteRenderContext *sprite0;
        SpriteRenderContext *sprite;
        s32 maskX;
        s32 maskY;
        s32 x;
        s32 y;

        sprite0 = (SpriteRenderContext *)e->spriteContext;
        /* @hack: pointer barrier prevents cc1 from coalescing `sprite0` with the later `sprite` reload (Quirk 6i). */
        __asm__ volatile("" : "=r"(sprite0) : "0"(sprite0));
        abr = 1;
        /* @hack: pin abr into $a1 (register asm above) ahead of GetTPage call. */
    __asm__ volatile("" : "=r"(abr) : "0"(abr));
        sprite0->activeFlag = 0;
        sprite = (SpriteRenderContext *)e->spriteContext;
        maskX = -0x40;
        x = sprite->vramX;
        maskY = -0x100;
        maskX = x & maskX;
        y = sprite->vramY;
        sprite->tpageBits = GetTPage(sprite->colorMode, abr, maskX, y & maskY);
    }
    SetupEntityScaleCallbacks(e);
    e->collisionMask = 0;
    e->targetX = 0;
    return e;
}

void EntityTimedStateSwitchTick(Entity *e) {
    PlatformActivationRefEntity *platRef = (PlatformActivationRefEntity *)e;
    PadSlot slot;
    void (*fn)();
    s16 m1;

    EntityUpdateCallback(e);
    if (((g_pGameState->frame_counter + platRef->spawn->framePhaseOffset) % 80) < 2) {
        register Entity *callArg PSX_REG("$4");

        callArg = e;
        /* @hack: pin callArg into $a0 (register asm above) ahead of SetEntitySpriteId. */
        __asm__ volatile("" : "=r"(callArg) : "0"(callArg));
        fn = EntityUpdateWithCollisionOffscreen;
        /* @hack: fn-barrier holds `la fn` ahead of the SLOT_STORE so it colors to $v1 (Quirk 5/6e). */
        __asm__ volatile("" : "=r"(fn) : "0"(fn));
        ((u8 *)e->spriteContext)[0xA] = 1;
        m1 = -1;
        SLOT_STORE(slot.s, e->tickMarker, m1, fn);
        SetEntitySpriteId(callArg, 0x88210498, 1);
    }
    CheckAndDisableChildEntityOffscreen(e);
}

void EntityUpdateWithCollisionOffscreen(Entity *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EVT_DAMAGE, 1);
    CheckAndDisableChildEntityOffscreen(e);
}

/* Offscreen cull: if this entity AND its linked child (+0x100) are both
 * offscreen, clear the child's active bit (+0x16 bit 0), detach it, and
 * notify the GameState event FSM with EVT_GAME_NOTIFY (3, arg 0, srcEntity=e).
 * First of a five-member family differing only in which linked slot is
 * culled (+0x100/+0x104/+0x108) and an optional trailing tick. */
void CheckAndDisableChildEntityOffscreen(OffscreenCullEntity *e) {
    GameState *gs;
    s16 m;
    FSM_REG(GsCullNotifyCB, fn, "$8");   /* $t0 home (jalr target) */
    FSM_REG(GsCullNotifyCB, ft, "$19");  /* $s3 then-fn (relays into $t0) */
    FSM_REG(s32, slotArg, "$18");        /* $s2 slot arg */
    s32 adj;
    s32 lo;
    int slotArgWide;
    s16 t;
    s16 s;
    FSM_REG(OffscreenCullEntity *, self, "$17");
    FSM_REG(s32, off, "$16");
    Entity *c;

    self = e;
    off = 0;
    if (self->cullChild != NULL) {
        if (IsEntityOffScreen((Entity *)self) != 0) {
            off = IsEntityOffScreen_EntityLoop(g_pGameState, self->cullChild) != 0;
        }
    }
    if (off != 0) {
        c = self->cullChild;
        *((u8 *)c + 0x16) &= 0xFE;
        gs = g_pGameState;
        self->cullChild = NULL;
        m = ((s16 *)&gs->event_marker)[1];
        if (m != 0) {
            t = m;
            FSM_RELAY(s, t); /* stages the survivor through $v0 */
            if (m > 0) {
                GsCullNotifySlot *base =
                    *(GsCullNotifySlot **)((u8 *)gs + *(s16 *)&gs->event_callback);
                slotArg = base[m - 1].arg;
                ft = base[m - 1].fn;
                FSM_RELAY(fn, ft);
            } else {
                fn = (GsCullNotifyCB)gs->event_callback;
            }
            slotArgWide = slotArg;
            lo = ((s16 *)&gs->event_marker)[0];
            if (s > 0) {
                adj = (s16)slotArgWide + lo;
            } else {
                adj = lo;
            }
            FSM_KEEP_LIVE(s);
            fn((void *)((u8 *)gs + adj), 3, 0, self);
        }
    }
}

INCLUDE_ASM("build/cxx", InitScaledPlatformEntity); /* src/cxx/objects.cc */

void EntityConditionalActivateTick(PlatformActivationEntity *e) {
    if ((g_pGameState->frame_counter & 0x7F) == e->spawn->activateFrame) {
        EntitySetState((Entity *)e, PLATFORM_ACTIVATE_BY_FRAME_STATE_MARKER,
                       PLATFORM_ACTIVATE_BY_FRAME_STATE_CALLBACK);
    }
    EntityUpdateCallback((Entity *)e);
    CheckAndDisableSpawnDataOffscreen((Entity *)e);
}

void EntityUpdateWithSpawnDataCheck(Entity *entity) {
    EntityUpdateCallback(entity);
    CheckAndDisableSpawnDataOffscreen(entity);
}

void EntityUpdateWithCollisionSpawnCheck(Entity *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EVT_DAMAGE, 1);
    CheckAndDisableSpawnDataOffscreen(e);
}

/* Sibling of CheckAndDisableChildEntityOffscreen for the +0x108 slot. */
void CheckAndDisableSpawnDataOffscreen(OffscreenCullEntity *e) {
    GameState *gs;
    s16 m;
    FSM_REG(GsCullNotifyCB, fn, "$8");   /* $t0 home (jalr target) */
    FSM_REG(GsCullNotifyCB, ft, "$19");  /* $s3 then-fn (relays into $t0) */
    FSM_REG(s32, slotArg, "$18");        /* $s2 slot arg */
    s32 adj;
    s32 lo;
    int slotArgWide;
    s16 t;
    s16 s;
    FSM_REG(OffscreenCullEntity *, self, "$17");
    FSM_REG(s32, off, "$16");
    Entity *c;

    self = e;
    off = 0;
    if (self->cullSpawnData != NULL) {
        if (IsEntityOffScreen((Entity *)self) != 0) {
            off = IsEntityOffScreen_EntityLoop(g_pGameState, self->cullSpawnData) != 0;
        }
    }
    if (off != 0) {
        c = self->cullSpawnData;
        *((u8 *)c + 0x16) &= 0xFE;
        gs = g_pGameState;
        self->cullSpawnData = NULL;
        m = ((s16 *)&gs->event_marker)[1];
        if (m != 0) {
            t = m;
            FSM_RELAY(s, t); /* stages the survivor through $v0 */
            if (m > 0) {
                GsCullNotifySlot *base =
                    *(GsCullNotifySlot **)((u8 *)gs + *(s16 *)&gs->event_callback);
                slotArg = base[m - 1].arg;
                ft = base[m - 1].fn;
                FSM_RELAY(fn, ft);
            } else {
                fn = (GsCullNotifyCB)gs->event_callback;
            }
            slotArgWide = slotArg;
            lo = ((s16 *)&gs->event_marker)[0];
            if (s > 0) {
                adj = (s16)slotArgWide + lo;
            } else {
                adj = lo;
            }
            FSM_KEEP_LIVE(s);
            fn((void *)((u8 *)gs + adj), 3, 0, self);
        }
    }
}

s32 EntitySimpleEventPassthrough_V2(Entity *entity, u32 event) {
    if ((event & 0xFFFF) == EVT_ANIM_END) {
        EntityProcessCallbackQueue(entity);
    }
    return 0;
}

s32 EntityEventTimerCountdownWithGameState(TimedByteWithTileEntity *e, u32 event) {
    u8 timer;
    u16 tileId;
    if ((event & 0xFFFF) == EVT_ANIM_END) {
        timer = e->timer - 1;
        e->timer = timer;
        if (timer == 0) {
            EntityProcessCallbackQueue((Entity *)e);
        } else {
            tileId = e->tileRecord->tileId;
            if ((u16)(tileId - 0x22) < 2 || tileId == 0x24) {
                ((u8 *)g_pGameState)[0x11A] = 0x14;
            }
        }
    }
    return 0;
}

void EntityHideAndDisable(Entity *e) {
    PaddedSlotPair slot;
    s16 m1;
    void (*fn)();

    ((u8 *)e->spriteContext)[0xA] = 0;
    EntitySetRenderFlags(e, 0);
    fn = EntityConditionalActivateTick;
    do {} while (0);
    m1 = -1;
    SLOT_STORE(slot.s[0], e->tickMarker, m1, fn);
    /* @hack: SLOT_CLEAR routes the scratch-build + struct-value-store through the macro so the marker/fn write order matches the original codegen; see memories/repo/decomp-patterns.md. */
    SLOT_CLEAR(slot.s[0], e->eventMarker);
}

INCLUDE_ASM("build/cxx", EntityShowAndActivate); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", InitEntityWithTypeBasedTimer); /* src/cxx/objects_made.cc */

void InitPlatformEntityState(Entity *e) {
    SpriteEntity *se = (SpriteEntity *)e;
    PlatformActivationRefEntity *platRef = (PlatformActivationRefEntity *)e;
    PadSlot slot;
    s16 m1;
    void (*fn)();

    do {} while (0);
    fn = EntityUpdateWithCollisionSpawnCheck;
    m1 = -1;
    SLOT_STORE(slot.s, e->tickMarker, m1, fn);
    fn = EntitySimpleEventPassthrough_V2;
    SLOT_STORE(slot.s, e->eventMarker, m1, fn);
    SetEntitySpriteId(e, platRef->spawn->spriteId, 1);
    SetAnimationLoopFrame(e, FE_CONTINUE);
    fn = EntityHideAndDisable;
    SLOT_STORE(slot.s, se->queuedStateMarker, m1, fn);
}

INCLUDE_ASM("build/cxx", InitDirectionalScaledEntity); /* src/cxx/objects.cc */

INCLUDE_ASM("build/cxx", PlatformTimerTickCallback); /* src/cxx/objects.cc */

void PlatformCollisionTickCallback(Entity *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EVT_DAMAGE, 1);
    CheckAndDisableSpawnRefOffscreen(e);
}

/* Sibling of CheckAndDisableChildEntityOffscreen for the +0x104 slot. */
void CheckAndDisableSpawnRefOffscreen(OffscreenCullEntity *e) {
    GameState *gs;
    s16 m;
    FSM_REG(GsCullNotifyCB, fn, "$8");   /* $t0 home (jalr target) */
    FSM_REG(GsCullNotifyCB, ft, "$19");  /* $s3 then-fn (relays into $t0) */
    FSM_REG(s32, slotArg, "$18");        /* $s2 slot arg */
    s32 adj;
    s32 lo;
    int slotArgWide;
    s16 t;
    s16 s;
    FSM_REG(OffscreenCullEntity *, self, "$17");
    FSM_REG(s32, off, "$16");
    Entity *c;

    self = e;
    off = 0;
    if (self->cullSpawnRef != NULL) {
        if (IsEntityOffScreen((Entity *)self) != 0) {
            off = IsEntityOffScreen_EntityLoop(g_pGameState, self->cullSpawnRef) != 0;
        }
    }
    if (off != 0) {
        c = self->cullSpawnRef;
        *((u8 *)c + 0x16) &= 0xFE;
        gs = g_pGameState;
        self->cullSpawnRef = NULL;
        m = ((s16 *)&gs->event_marker)[1];
        if (m != 0) {
            t = m;
            FSM_RELAY(s, t); /* stages the survivor through $v0 */
            if (m > 0) {
                GsCullNotifySlot *base =
                    *(GsCullNotifySlot **)((u8 *)gs + *(s16 *)&gs->event_callback);
                slotArg = base[m - 1].arg;
                ft = base[m - 1].fn;
                FSM_RELAY(fn, ft);
            } else {
                fn = (GsCullNotifyCB)gs->event_callback;
            }
            slotArgWide = slotArg;
            lo = ((s16 *)&gs->event_marker)[0];
            if (s > 0) {
                adj = (s16)slotArgWide + lo;
            } else {
                adj = lo;
            }
            FSM_KEEP_LIVE(s);
            fn((void *)((u8 *)gs + adj), 3, 0, self);
        }
    }
}

INCLUDE_ASM("build/cxx", PlatformEventHandlerSpawnEffect); /* src/cxx/objects_made.cc */

void PlatformHideAndDisable(Entity *e) {
    PaddedSlotPair slot;
    s16 m1;
    void (*fn)();

    ((u8 *)e->spriteContext)[0xA] = 0;
    EntitySetRenderFlags(e, 0);
    fn = PlatformTimerTickCallback;
    do {} while (0);
    m1 = -1;
    SLOT_STORE(slot.s[0], e->tickMarker, m1, fn);
    /* @hack: SLOT_CLEAR routes the scratch-build + struct-value-store through the macro so the marker/fn write order matches the original codegen; see memories/repo/decomp-patterns.md. */
    SLOT_CLEAR(slot.s[0], e->eventMarker);
}

INCLUDE_ASM("build/cxx", PlatformShowAndActivate); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", InitBouncableClayEntity); /* src/cxx/objects_made.cc */

/* Byte-identical duplicate of CheckAndDisableChildEntityOffscreen (the
 * original binary compiled the same code twice). */
void EntityOffScreenChildCleanup(OffscreenCullEntity *e) {
    GameState *gs;
    s16 m;
    FSM_REG(GsCullNotifyCB, fn, "$8");   /* $t0 home (jalr target) */
    FSM_REG(GsCullNotifyCB, ft, "$19");  /* $s3 then-fn (relays into $t0) */
    FSM_REG(s32, slotArg, "$18");        /* $s2 slot arg */
    s32 adj;
    s32 lo;
    int slotArgWide;
    s16 t;
    s16 s;
    FSM_REG(OffscreenCullEntity *, self, "$17");
    FSM_REG(s32, off, "$16");
    Entity *c;

    self = e;
    off = 0;
    if (self->cullChild != NULL) {
        if (IsEntityOffScreen((Entity *)self) != 0) {
            off = IsEntityOffScreen_EntityLoop(g_pGameState, self->cullChild) != 0;
        }
    }
    if (off != 0) {
        c = self->cullChild;
        *((u8 *)c + 0x16) &= 0xFE;
        gs = g_pGameState;
        self->cullChild = NULL;
        m = ((s16 *)&gs->event_marker)[1];
        if (m != 0) {
            t = m;
            FSM_RELAY(s, t); /* stages the survivor through $v0 */
            if (m > 0) {
                GsCullNotifySlot *base =
                    *(GsCullNotifySlot **)((u8 *)gs + *(s16 *)&gs->event_callback);
                slotArg = base[m - 1].arg;
                ft = base[m - 1].fn;
                FSM_RELAY(fn, ft);
            } else {
                fn = (GsCullNotifyCB)gs->event_callback;
            }
            slotArgWide = slotArg;
            lo = ((s16 *)&gs->event_marker)[0];
            if (s > 0) {
                adj = (s16)slotArgWide + lo;
            } else {
                adj = lo;
            }
            FSM_KEEP_LIVE(s);
            fn((void *)((u8 *)gs + adj), 3, 0, self);
        }
    }
}

void EntityTick_CollisionWithCleanup(Entity *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EVT_DAMAGE, 2);
    EntityOffScreenChildCleanup(e);
}

void HazardTimerTickCallback(HazardTimerEntity *e) {
    EntityUpdateCallback((Entity *)e);
    EntityOffScreenChildCleanup((Entity *)e);
    if (e->timer != 0) {
        e->timer -= 1;
        if (e->timer == 0) {
            EntitySetState((Entity *)e, HAZARD_TIMER_EXPIRED_STATE_MARKER,
                           HAZARD_TIMER_EXPIRED_STATE_CALLBACK);
        }
    }
}

s32 HazardEventHandler_0x1001(Entity *e, u32 ev, u32 a2, u32 a3) {
    if ((ev & 0xFFFF) == EVT_SET_READY) {
        EntitySetState(e, HAZARD_READY_STATE_MARKER,
                       HAZARD_READY_STATE_CALLBACK);
    }
    return 0;
}

s32 HazardEventHandler_0x1001_V2(Entity *e, u32 ev, u32 a2, u32 a3) {
    u32 maskedEv = ev & 0xFFFF;
    if (maskedEv == EVT_SET_READY) {
        EntitySetState(e, HAZARD_READY_STATE_MARKER,
                       HAZARD_READY_STATE_CALLBACK);
    }
    if (maskedEv == EVT_ANIM_END) {
        EntityProcessCallbackQueue(e);
    }
    return 0;
}

s32 EntityEventPassthrough_Event2(Entity *entity, u32 event) {
    if ((event & 0xFFFF) == EVT_ANIM_END) {
        EntityProcessCallbackQueue(entity);
    }
    return 0;
}

extern void InterpolateTimedPathPosition(u16 *time, s16 *out, u8 *pathData, s16 duration, s32 unused);

void EntityPathMovementUpdate(TimedPathEntity *e) {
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

/* Returns the BounceClay enemy to idle: re-installs
 * EntityTick_CollisionWithCleanup on the +0x00 tick slot and
 * HazardEventHandler_0x1001 on the +0x08 event slot, then switches the
 * sprite to 0xF175320E (idle animation). Called after a bounce settles. */
void BounceClay_IdleState(Entity *e) {
    PadSlot slot;
    s16 m1;
    void (*fn)();

    do {} while (0);
    fn = EntityTick_CollisionWithCleanup;
    do {} while (0);
    m1 = -1;
    SLOT_STORE(slot.s, e->tickMarker, m1, fn);
    fn = (void (*)())HazardEventHandler_0x1001;
    SLOT_STORE(slot.s, e->eventMarker, m1, fn);
    SetEntitySpriteId(e, SPR_OBJECT_BUBBLE_BOUNCE_IDLE, 1);
}

/* Destroying state for a bounce-clay hazard: arms the +0x110 timer, installs
 * the hazard timer tick + event passthrough, swaps to the destroying sprite,
 * and queues BounceClay_HiddenState as the next state. */
void BounceClay_HiddenState(Entity *e);

void BounceClay_DestroyingState(HazardTimerEntity *e) {
    TripadSlot slot;
    void (*fn)();
    s16 m1;
    Entity *entity = (Entity *)e;
    SpriteEntity *spriteEntity = (SpriteEntity *)e;

    e->timer = 0x12C;
    do {} while (0);
    fn = (void (*)())HazardTimerTickCallback;
    m1 = -1;
    SLOT_STORE(slot.s, entity->tickMarker, m1, fn);
    fn = (void (*)())EntityEventPassthrough_Event2;
    SLOT_STORE(slot.s, entity->eventMarker, m1, fn);
    SetEntitySpriteId(entity, SPR_OBJECT_BUBBLE_BOUNCE_BURST, 1);
    fn = BounceClay_HiddenState;
    SLOT_STORE(slot.s, spriteEntity->queuedStateMarker, m1, fn);
}

INCLUDE_ASM("build/cxx", HazardActiveState); /* src/cxx/objects_made.cc */

/* Hidden state for a bounce-clay hazard: clears the event slot, installs the
 * hazard timer tick, sets the hidden sprite + blank anim, drops render flags,
 * and clears the child sprite-context active byte. */
void BounceClay_HiddenState(Entity *e) {
    PaddedSlotPair slot;
    s16 m1;
    void (*fn)();

    SLOT_CLEAR(slot.s[0], e->eventMarker);
    fn = HazardTimerTickCallback;
    m1 = -1;
    do { slot.s[0].markerLo = 0; slot.s[0].markerHi = m1; slot.s[0].fn = fn; } while (0);
    *(CallbackSlot *)&e->tickMarker = slot.s[0];
    SetEntitySpriteId(e, 0xE7443A6F, 1);
    SetAnimationTargetFrameIndex(e, 0);
    EntitySetRenderFlags(e, 0);
    *((u8 *)e->spriteContext + 0xA) = 0;
}

INCLUDE_ASM("build/cxx", InitFireWall); /* src/cxx/objects.cc */

void TimedEntityTickCallback(TimedByteEntity *e) {
    if (e->timer != 0) {
        e->timer -= 1;
        if (e->timer == 0) {
            EntityProcessCallbackQueue((Entity *)e);
        }
    }
    EntityUpdateCallback((Entity *)e);
}

void TimedEntityTickCallbackWithCollision(TimedByteEntity *e) {
    if (e->timer != 0) {
        e->timer -= 1;
        if (e->timer == 0) {
            EntityProcessCallbackQueue((Entity *)e);
        }
    }
    EntityUpdateWithCollisionWrapper((Entity *)e);
}

void EntityUpdateWithCollisionWrapper(Entity *e) {
    EntityUpdateCallback(e);
    CollisionCheckWrapper(e, 2, EVT_DAMAGE, 1);
}

s32 SwitchEventHandler_SetGameFlag(SwitchFlagEntity *e, u32 event) {
    if ((event & 0xFFFF) == EVT_ANIM_END) {
        u16 val = e->spawn->tileId;
        if ((u16)(val - 0x22) < 2 || val == 0x24) {
            *(u8 *)&g_pGameState->screen_shake_index = 0x14;
        }
    }
    return 0;
}

void EntityIncrementWorldX(Entity *e) {
    e->worldX += 1;
}

extern void InitSwitchActivatedState(Entity *e);

/* Hides an entity for 0x1E ticks: arms the byte timer at +0x104, clears the
 * child sub-entity's active byte (+0x34 -> +0xA), drops render flags, then
 * installs the timed-tick callback, clears the event slot, and queues
 * InitSwitchActivatedState to fire when the timer elapses. */
void EntityHideWithTimer(TimedByteEntity *e) {
    PaddedSlotPair slot;
    s16 m1;
    void (*fn)();

    e->timer = 0x1E;
    *((u8 *)e->sprite.base.spriteContext + 0xA) = 0;
    EntitySetRenderFlags((Entity *)e, 0);
    fn = TimedEntityTickCallback;
    m1 = -1;
    SLOT_STORE(slot.s[0], e->sprite.base.tickMarker, m1, fn);
    SLOT_CLEAR(slot.s[0], e->sprite.base.eventMarker);
    fn = InitSwitchActivatedState;
    SLOT_STORE(slot.s[0], e->sprite.queuedStateMarker, m1, fn);
}

INCLUDE_ASM("build/cxx", InitSwitchActivatedState); /* src/cxx/objects_made.cc */

void InitSwitchMovingState(Entity *e) {
    PadSlot slot;
    s16 m1 = -1;
    void (*fn)();

    fn = EntityUpdateWithCollisionWrapper;
    SLOT_STORE(slot.s, e->tickMarker, m1, fn);
    fn = EntityIncrementWorldX;
    SLOT_STORE(slot.s, e->renderMarker, m1, fn);
}

INCLUDE_ASM("build/cxx", InitSwitchBlockEntity); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", TrackerEntityTickCallback); /* src/cxx/objects.cc */

INCLUDE_ASM("build/cxx", EntityEventHandler_SetFlag0x110); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", InitEnemySpawnerEntity); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", SpawnerEntityTickCallback); /* src/cxx/drifters.cc */

INCLUDE_ASM("build/cxx", InitTriggerZoneEntity); /* src/cxx/teleporter.cc */

INCLUDE_ASM("build/cxx", TeleporterTickCallback); /* src/cxx/objects.cc */

INCLUDE_ASM("build/cxx", TeleporterActivateTickCallback); /* src/cxx/teleport_out.cc */

s32 TeleporterEventPassthrough_Event2(Entity *entity, u32 event) {
    if ((event & 0xFFFF) == EVT_ANIM_END) {
        EntityProcessCallbackQueue(entity);
    }
    return 0;
}

INCLUDE_ASM("build/cxx", TeleporterActivate); /* src/cxx/objects.cc */

INCLUDE_ASM("build/cxx", InitTeleporterActivatingState); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", CreateCameraEntity); /* src/cxx/objects.cc */

INCLUDE_ASM("build/cxx", TeleporterTransitionTickCallback); /* src/cxx/objects_made.cc */

INCLUDE_ASM("build/cxx", TeleporterPortalEventHandler); /* src/cxx/portal.cc */

/* Teleporter "exit/settle" state: if a linked entity (+0x108) exists, hides its
 * sprite context (active byte +0xA = 0); restores the entity's render scale
 * (0x50/0x54) from the saved value at +0x104; installs the plain update tick +
 * the portal event handler on the tick/event slots; swaps to the exit sprite
 * (0x1A2AB594) and clears the render flags. */
INCLUDE_ASM("build/cxx", TeleporterExitState); /* src/cxx/objects.cc */

INCLUDE_ASM("build/cxx", InitIndexedSpriteEntity); /* src/cxx/objects_made.cc */

/* CheckAndDisableChildEntityOffscreen + unconditional EntityUpdateCallback
 * tick afterwards (per-frame parent cleanup wrapper). */
void EntityOffscreenParentCleanupTick(OffscreenCullEntity *e) {
    GameState *gs;
    s16 m;
    FSM_REG(GsCullNotifyCB, fn, "$8");   /* $t0 home (jalr target) */
    FSM_REG(GsCullNotifyCB, ft, "$19");  /* $s3 then-fn (relays into $t0) */
    FSM_REG(s32, slotArg, "$18");        /* $s2 slot arg */
    s32 adj;
    s32 lo;
    int slotArgWide;
    s16 t;
    s16 s;
    FSM_REG(OffscreenCullEntity *, self, "$16");
    FSM_REG(s32, off, "$17");
    Entity *c;

    self = e;
    off = 0;
    if (self->cullChild != NULL) {
        if (IsEntityOffScreen((Entity *)self) != 0) {
            off = IsEntityOffScreen_EntityLoop(g_pGameState, self->cullChild) != 0;
        }
    }
    if (off != 0) {
        c = self->cullChild;
        *((u8 *)c + 0x16) &= 0xFE;
        gs = g_pGameState;
        self->cullChild = NULL;
        m = ((s16 *)&gs->event_marker)[1];
        if (m != 0) {
            t = m;
            FSM_RELAY(s, t); /* stages the survivor through $v0 */
            if (m > 0) {
                GsCullNotifySlot *base =
                    *(GsCullNotifySlot **)((u8 *)gs + *(s16 *)&gs->event_callback);
                slotArg = base[m - 1].arg;
                ft = base[m - 1].fn;
                FSM_RELAY(fn, ft);
            } else {
                fn = (GsCullNotifyCB)gs->event_callback;
            }
            slotArgWide = slotArg;
            lo = ((s16 *)&gs->event_marker)[0];
            if (s > 0) {
                adj = (s16)slotArgWide + lo;
            } else {
                adj = lo;
            }
            FSM_KEEP_LIVE(s);
            fn((void *)((u8 *)gs + adj), 3, 0, self);
        }
    }
    EntityUpdateCallback((Entity *)self);
}

INCLUDE_ASM("build/cxx", InitCameraTrackingEntity); /* src/cxx/objects_made.cc */

void SoundEmitterDestroyCallback(Entity *e, u32 flags) {
    e->collisionVtable = &CAMERA_TRACKING_ENTITY_VTABLE;
    StopSPUVoice((s32)e->renderCallback);
    e->collisionVtable = &ENTITY_FREE_ONLY_VTABLE;
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

INCLUDE_ASM("build/cxx", SoundEmitterWithPanningTick); /* src/cxx/objects.cc */

void EntityDestroyCallback_Vt80011068(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &INDEXED_SPRITE_ENTITY_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, entity, 0, 0);
    }
}

void EntityDestroyCallback_Vt80011088(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &CAMERA_HELPER_ENTITY_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, entity, 0, 0);
    }
}

void EntityDestroyCallback_Vt800110A8(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &TRIGGER_ZONE_ENTITY_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, entity, 0, 0);
    }
}

void EntityDestroyCallback_Vt800111C8(Entity *e, u32 flags) {
    e->collisionVtable = &ENTITY_FREE_ONLY_VTABLE;
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}

void EntityDestroyCallback_Vt800110E8(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &SWITCH_BLOCK_ENTITY_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, entity, 0, 0);
    }
}

void EntityDestroyCallback_Vt80011108(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &SCALED_MOVING_ENTITY_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, entity, 0, 0);
    }
}

void EntityDestroyCallback_Vt80011128(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &BOUNCABLE_CLAY_ENTITY_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, entity, 0, 0);
    }
}

void EntityDestroyCallback_Vt80011148(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &DIRECTIONAL_SCALED_ENTITY_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, entity, 0, 0);
    }
}

void EntityDestroyCallback_Vt80011168(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &SCALED_PLATFORM_ENTITY_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, entity, 0, 0);
    }
}

void EntityDestroyCallback_Vt80011188(SpriteEntity *entity, s32 flags) {
    entity->base.collisionVtable = &ALT_COLLECTIBLE_ENTITY_VTABLE;
    DestroyEntityAndFreeMemory(entity, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, entity, 0, 0);
    }
}

void NopStub_80045e70(void) {
}

void NopStub_80045e78(void) {
}

void EntityDestroyCallback_Vt800111C8_80045e80(Entity *entity, u32 flag) {
    entity->collisionVtable = &ENTITY_FREE_ONLY_VTABLE;
    if (flag & 1) {
        FreeEntityNoTeardown_80045eb4(entity, 0x1C);
    }
}

void FreeEntityNoTeardown_80045eb4(Entity *e, u32 size) {
    FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
}
extern void EntityShowAndActivate();
extern void PlatformShowAndActivate();
extern void HazardActiveState();
extern void TeleporterActivate();
extern void TeleporterExitState();
u32 D_800A5AD8[2] asm("D_800A5AD8") = {0x32444E45, 0x00000000};
u32 D_800A5AE0 asm("D_800A5AE0") = 0xFFFF0000;
EntityCallback D_800A5AE4 asm("D_800A5AE4") = (EntityCallback)EntityHideAndDisable;
u32 PLATFORM_ACTIVATE_BY_FRAME_STATE_MARKER asm("D_800A5AE8") = 0xFFFF0000;
EntityCallback PLATFORM_ACTIVATE_BY_FRAME_STATE_CALLBACK asm("D_800A5AEC") = (EntityCallback)EntityShowAndActivate;
u32 D_800A5AF0 asm("D_800A5AF0") = 0xFFFF0000;
EntityCallback D_800A5AF4 asm("D_800A5AF4") = (EntityCallback)PlatformShowAndActivate;
u32 D_800A5AF8 asm("D_800A5AF8") = 0xFFFF0000;
EntityCallback D_800A5AFC asm("D_800A5AFC") = (EntityCallback)PlatformHideAndDisable;
u32 D_800A5B00 asm("D_800A5B00") = 0xFFFF0000;
EntityCallback D_800A5B04 asm("D_800A5B04") = (EntityCallback)BounceClay_IdleState;
u32 HAZARD_TIMER_EXPIRED_STATE_MARKER asm("D_800A5B08") = 0xFFFF0000;
EntityCallback HAZARD_TIMER_EXPIRED_STATE_CALLBACK asm("D_800A5B0C") = (EntityCallback)HazardActiveState;
u32 HAZARD_READY_STATE_MARKER asm("D_800A5B10") = 0xFFFF0000;
EntityCallback HAZARD_READY_STATE_CALLBACK asm("D_800A5B14") = (EntityCallback)BounceClay_DestroyingState;
u32 D_800A5B18 asm("D_800A5B18") = 0xFFFF0000;
EntityCallback D_800A5B1C asm("D_800A5B1C") = (EntityCallback)EntityHideWithTimer;
u32 D_800A5B20 asm("D_800A5B20") = 0xFFFF0000;
EntityCallback D_800A5B24 asm("D_800A5B24") = (EntityCallback)TeleporterActivate;
u32 D_800A5B28 asm("D_800A5B28") = 0xFFFF0000;
EntityCallback D_800A5B2C asm("D_800A5B2C") = (EntityCallback)TeleporterExitState;
