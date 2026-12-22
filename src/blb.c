#include "common.h"
#include "functions.h"
#include "Game/blb_records.h"
#include "Game/player_state.h"
#include "Game/callback_slot.h"

extern u8 *g_pBlbHeapBase;

/* The destruct/notify slot of the entity vtable: a {this-adjustment, handler}
 * pair, the same shape as the {argOffset, tickFn} pair BlbEntityVtable names
 * at +0x10/+0x14. The handler is invoked as fn(entity + adjust, eventId). */
typedef struct BlbEntityDestructVtable {
    /* 0x00 */ u8  _pad00[0x08];
    /* 0x08 */ s16 adjust;
    /* 0x0A */ u8  _pad0A[2];
    /* 0x0C */ void (*notifyFn)(void *self, s16 eventId);
} BlbEntityDestructVtable;
extern u8 g_EntityVtable_SimpleDestruct[];
extern u8 g_EntityVtable_LevelDestroy[];

extern u8 CdBLB_ReadSectors(u16 arg0, u16 arg1);

/* u32->u16 trampoline around CdBLB_ReadSectors. Installed by LoadBLBHeader
 * as the streaming-read callback in InitLevelDataContext so the asset
 * loader can call back into the CD layer with a stable signature. */
u8 BLB_ReadSectorsWrapper(u32 sector, u32 count) {
    return CdBLB_ReadSectors((u16)sector, (u16)count);
}

extern void InitMenuEntityWithVtable(Entity *entity, s32 arg);
extern u8 *PassThroughFunction(u8 *ptr);
extern void RemoveEntityFromAllLists(GameState *gs, Entity *child);
void RemoveFromUpdateQueue(u8 *entity);
extern void RemoveFromZOrderList(u8 *entity);
extern void ClearEntityDefList(u8 *entity);
extern void builtin_delete(u8 *ptr);
extern void ConditionalDelete(u8 *ptr, s32 type);

/* Generic constructor for a BLB-heap-allocated entity: runs the standard
 * vtable init, patches the vtable ptr at +0x18 to g_EntityVtable_SimpleDestruct,
 * then pass-initialises the embedded sub-object at +0x84. */
BlbEntityWithSpriteSubobject *InitEntityWithTable(BlbEntityWithSpriteSubobject *entity) {
    InitMenuEntityWithVtable(&entity->base, 0);
    entity->base.collisionVtable = g_EntityVtable_SimpleDestruct;
    PassThroughFunction(&entity->spriteSubobject);
    return entity;
}

/* BLB bootstrap. Reads the first two sectors (0x1000-byte BLB header) into
 * the BLB heap, stashes the GameState ptr, writes the 0x01234567 sentinel
 * into GameState+0x12C, then hands off to InitLevelDataContext (with
 * BLB_ReadSectorsWrapper as the I/O callback) and SetSpriteTables. */
INCLUDE_ASM("build/cxx", LoadBLBHeader); /* src/cxx/game_state_setup.cc */

/* GameState teardown. Swaps the polymorphic vtable slot (+0x18) to
 * SimpleDestruct for cleanup, drops from update / Z-order / def lists, deletes
 * the previous spawn-list buffer at +0x3C and the embedded LevelDataContext at
 * +0x84, swaps the vtable to LevelDestroy, then (if flags&1) frees the scene
 * object itself back to the BLB heap. */
void DestroyEntity(u8 *entity, s32 flags) {
    GameState *gs = (GameState *)entity;
    gs->postRenderCallbackContext = g_EntityVtable_SimpleDestruct;
    RemoveFromUpdateQueue(entity);
    RemoveFromZOrderList(entity);
    ClearEntityDefList(entity);
    FreeEntityLists(entity);
    if (gs->previous_spawn_list != NULL) {
        builtin_delete(gs->previous_spawn_list);
    }
    ConditionalDelete((u8 *)&gs->level_context, 2);
    gs->postRenderCallbackContext = g_EntityVtable_LevelDestroy;
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, entity, 0, 0);
    }
}

/* Frees the scene's tile-render lookup table (ptr at +0x108, count at +0x104)
 * back to the BLB heap and zeroes the queue-busy latch at heap+0xA08A. Likely
 * should be FreeTileRenderState. */
void RemoveFromUpdateQueue(u8 *entity) {
    u8 *heap = (u8 *)g_pBlbHeapBase;
    GameState *gs = (GameState *)entity;

    ((BlbHeapHeader *)heap)->queueBusyLatch = 0;
    if (gs->tile_render_state_ptr != NULL) {
        FreeFromHeap(heap, gs->tile_render_state_ptr, 0, 0);
        gs->tile_render_state_ptr = NULL;
        gs->tile_render_state_count = 0;
    }
}

/* Walks this entity's per-instance Z-order array (count at +0x114, base at
 * +0x110), fires the child destruct vtable (type 3) on each, then frees the
 * array back to the BLB heap and clears the count. */
/* Tears down GameState's palette-group array at +0x110/+0x114: deletes each
 * live group through its virtual destructor (the 3 passed as a1 is gcc's hidden
 * "destroy and free" flag, not an event id), then frees and clears the array.
 */
INCLUDE_ASM("build/cxx", RemoveFromZOrderList); /* src/cxx/blb.cc */

/* Main per-frame entity tick driver (input is a GameState*). Walks the
 * update list at GameState+0x1C, dispatches each entity's tick vtable,
 * fires UpdateCameraPositionSmooth once at the player anchor (state >=
 * 0x7D0), runs DeferredEntityRemoval after each, bumps frame counter +0x10C. */
INCLUDE_ASM("build/cxx", EntityTickLoopWithCamera); /* src/cxx/level_lists.cc */

/* Single-entity removal path used inside the tick loop. If the kill-request
 * fields at +0x34/+0x38 are set, drops from update / render / tick lists,
 * fires the destruct vtable (type 3), then clears the request. */
/* Single-entity removal path used inside the tick loop. If the kill-request
 * fields at +0x34/+0x38 are set, drops from update / render / tick lists,
 * fires the destruct vtable (type 3), then clears the request. */
void DeferredEntityRemoval(u8 *e) {
    register u8 *req PSX_REG("$5"); /* pin: load lands directly in the a1 arg */

    req = *(u8 **)(e + 0x34);
    if (req == NULL) {
        return;
    }
    if (*(s32 *)(e + 0x38) == 0) {
        RemoveEntityFromAllLists((Entity *)e, (Entity *)req);
        *(u32 *)(e + 0x34) = 0;
    } else {
        RemoveEntityFromUpdateQueue(e, req);
        if (*(s32 *)(e + 0x38) != 1) {
            RemoveFromRenderList(e, *(void **)(e + 0x38));
        }
        RemoveFromTickList(e, *(void **)(e + 0x34));
        {
            u8 *req2 = *(u8 **)(e + 0x34); /* unpinned: colors $v1 */
            if (req2 != NULL) {
                u8 *vt = *(u8 **)(req2 + 0x18);
                s16 ofs = *(s16 *)(vt + 8);
                void (*fn)(u8 *, s32) = *(void (**)(u8 *, s32))(vt + 0xC);
                fn(req2 + ofs, 3);
            }
        }
        *(u32 *)(e + 0x34) = 0;
    }
    *(u32 *)(e + 0x38) = 0;
}

/* Drains every entity from the update list (GameState+0x1C), firing the
 * secondary destruct vtable on each followed by the same teardown that
 * DeferredEntityRemoval performs. Used at level teardown / scene switches. */
INCLUDE_ASM("build/cxx", EntityRemoval); /* src/cxx/level_lists.cc */

/* Plain (no-camera) variant of the per-frame tick driver. Iterates the
 * GameState tick list at +0x1C, fetches the tick fn at vtable+0x14 and the
 * arg-offset at vtable+0x10, and invokes tick_fn(entity + offset). */
void EntityTickLoop(GameState *gameState) {
    EntityListNode *node;

    node = gameState->tick_list_head;
    while (node) {
        u8 *entity = (u8 *)node->entity;
        BlbEntityVtable *vtable = (BlbEntityVtable *)((Entity *)entity)->collisionVtable;
        s16 offset = vtable->argOffset;
        vtable->tickFn((void *)(entity + offset));
        node = node->next;
    }
}

/* Per-frame entity render pass. If the dirty flag at +0x130 is set, copies
 * the queued backdrop RGB at +0x131..+0x133 into both GPU draw-env buffers
 * on the BLB heap (offsets 0x1D and 0x505D -- the double-buffered DRAWENVs),
 * then walks the render list at +0x20 and calls each entity's render vtable. */
void RenderEntities(void *arg0) {
    u8 *gs = (u8 *)arg0;
    u8 *heap;
    u8 *node;

    if (gs[0x130] != 0) {
        u8 r, g, b;
        heap = (u8 *)g_pBlbHeapBase;
        r = gs[0x131];
        g = gs[0x132];
        b = gs[0x133];
        heap[0x1D] = r;
        heap[0x1E] = g;
        heap[0x1F] = b;
        heap[0x505D] = r;
        heap[0x505E] = g;
        heap[0x505F] = b;
        gs[0x130] = 0;
    }

    /* tick-list traversal (no per-node action in the original) */
    {
        u8 *t = *(u8 **)(gs + 0x1C);
        while (t != NULL) {
            t = *(u8 **)(t + 0x0);
        }
    }

    /* render-list dispatch */
    node = *(u8 **)(gs + 0x20);
    while (node != NULL) {
        u8 *obj = *(u8 **)(node + 0x4);
        u8 *vtable = *(u8 **)(obj + 0xC);
        s16 argOff = *(s16 *)(vtable + 0x8);
        void (*fn)(void *) = *(void (**)(void *))(vtable + 0xC);
        fn(obj + argOff);
        node = *(u8 **)(node + 0x0);
    }
}

/* Default destruct vtable entry. When dispatched with type 3 (the "request
 * kill" code used by DeferredEntityRemoval / EntityRemoval /
 * RemoveFromZOrderList) it stashes arg3/arg2 into the entity's +0x34/+0x38
 * kill-request slots; for any other type it returns 0 with no effect. */
s32 EntityDestructCallback(Entity *entity, u16 msg, u32 arg2, u32 arg3) {
    if (msg == 3) {
        *(u32 *)((u8 *)entity + 0x34) = arg3;
        *(u32 *)((u8 *)entity + 0x38) = arg2;
    }
    return 0;
}

/* Inserts `entity` into the GameState's z-sorted tick list (head at +0x1C),
 * keeping nodes ascending by Entity.allocSize (+0x10). Allocates an 8-byte EntityListNode
 * from the BLB heap for each insert. Empty-list and append-at-tail cases share
 * the node-init tail. */
void AddToZOrderList(GameState *list, Entity *entity) {
    EntityListNode *newNode;
    EntityListNode *node;
    EntityListNode *head;
    EntityListNode *prev;
    s32 align;
    s32 key;
    u8 inserted;

    head = list->tick_list_head;
    if (head == NULL) {
        newNode = (EntityListNode *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);
        list->tick_list_head = newNode;
        goto init;
    }
    node = head;
    prev = NULL;
    inserted = 0;
    key = entity->allocSize;
loop:
    if (node != NULL) {
        do {
            align = 8;
            if (node->entity->allocSize >= key) {
                newNode = (EntityListNode *)AllocateFromHeap(g_pBlbHeapBase, align, 1, 0);
                if (prev == NULL) {
                    list->tick_list_head = newNode;
                } else {
                    prev->next = newNode;
                }
                newNode->next = node;
                newNode->entity = entity;
                inserted = 1;
            } else {
                prev = node;
                node = node->next;
                goto loop;
            }
        } while (0);
    }
    if (inserted == 0) {
        newNode = (EntityListNode *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);
        prev->next = newNode;
    init:
        newNode->next = NULL;
        newNode->entity = entity;
    }
}

/* Node of the z-sorted *render* list (GameState +0x20). Same 8-byte cell as
 * EntityListNode, but the payload is a sprite render context (BasicEntity),
 * sorted on its zOrder at +0x08 rather than on an Entity field. */
typedef struct RenderListNode {
    /* 0x00 */ struct RenderListNode *next;
    /* 0x04 */ BasicEntity *item;
} RenderListNode;

/* Inserts `item` into the GameState's render list (head at +0x20), keeping
 * nodes *descending* by BasicEntity.zOrder (+0x08) -- the mirror image of
 * AddToZOrderList's ascending order, so back-to-front draw order falls out of
 * a forward walk. Otherwise identical: 8-byte node from the BLB heap, and the
 * empty-list / append-at-tail cases share the node-init tail. */
void AddToXPositionList(GameState *list, BasicEntity *item) {
    RenderListNode *newNode;
    RenderListNode *node;
    RenderListNode *head;
    RenderListNode *prev;
    s32 align;
    s32 key;
    u8 inserted;

    head = (RenderListNode *)list->render_list_head;
    if (head == NULL) {
        newNode = (RenderListNode *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);
        list->render_list_head = (EntityListNode *)newNode;
        goto init;
    }
    node = head;
    prev = NULL;
    inserted = 0;
    key = item->zOrder;
loop:
    if (node != NULL) {
        do {
            align = 8;
            if (node->item->zOrder <= key) {
                newNode = (RenderListNode *)AllocateFromHeap(g_pBlbHeapBase, align, 1, 0);
                if (prev == NULL) {
                    list->render_list_head = (EntityListNode *)newNode;
                } else {
                    prev->next = newNode;
                }
                newNode->next = node;
                newNode->item = item;
                inserted = 1;
            } else {
                prev = node;
                node = node->next;
                goto loop;
            }
        } while (0);
    }
    if (inserted == 0) {
        newNode = (RenderListNode *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);
        prev->next = newNode;
    init:
        newNode->next = NULL;
        newNode->item = item;
    }
}

/* Inserts `entity` into the GameState's collision/update queue (head at +0x24).
 * Byte-for-byte the AddToZOrderList body with a different list head. */
void AddToUpdateQueue(GameState *list, Entity *entity) {
    EntityListNode *newNode;
    EntityListNode *node;
    EntityListNode *head;
    EntityListNode *prev;
    s32 align;
    s32 key;
    u8 inserted;

    head = list->collision_list_head;
    if (head == NULL) {
        newNode = (EntityListNode *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);
        list->collision_list_head = newNode;
        goto init;
    }
    node = head;
    prev = NULL;
    inserted = 0;
    key = entity->allocSize;
loop:
    if (node != NULL) {
        do {
            align = 8;
            if (node->entity->allocSize >= key) {
                newNode = (EntityListNode *)AllocateFromHeap(g_pBlbHeapBase, align, 1, 0);
                if (prev == NULL) {
                    list->collision_list_head = newNode;
                } else {
                    prev->next = newNode;
                }
                newNode->next = node;
                newNode->entity = entity;
                inserted = 1;
            } else {
                prev = node;
                node = node->next;
                goto loop;
            }
        } while (0);
    }
    if (inserted == 0) {
        newNode = (EntityListNode *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);
        prev->next = newNode;
    init:
        newNode->next = NULL;
        newNode->entity = entity;
    }
}

/* Word-aligned view of an EntityDefinition, used only for the block copy in
 * AddToEntityList. EntityDefinition is all u16, so it carries 2-byte alignment
 * and cc1 copies it with the unaligned lwl/lwr + swl/swr pairs; the ROM's copy
 * is six plain lw/sw, i.e. the original descriptor type was word-aligned. */
typedef struct EntityDefinitionWords {
    u32 w[6];
} EntityDefinitionWords;

/* Node of the spawn-definition list (GameState +0x28). */
typedef struct EntityDefinitionNode {
    /* 0x00 */ struct EntityDefinitionNode *next;
    /* 0x04 */ EntityDefinition *def;
} EntityDefinitionNode;

/* Takes a private BLB-heap copy of the caller's 24-byte spawn descriptor and
 * prepends it to the GameState's spawn-definition list (+0x28). Two heap
 * allocations per call: 0x18 for the copy, 8 for the list cell. */
void AddToEntityList(GameState *list, EntityDefinition *def) {
    EntityDefinition *copy;
    EntityDefinitionNode *node;

    copy = (EntityDefinition *)AllocateFromHeap(g_pBlbHeapBase, 0x18, 1, 0);
    *(EntityDefinitionWords *)copy = *(EntityDefinitionWords *)def;
    node = (EntityDefinitionNode *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);
    node->next = (EntityDefinitionNode *)list->entity_spawn_list;
    node->def = copy;
    list->entity_spawn_list = (EntityListNode *)node;
}

/* Singly-linked node prepended to an object's entity-definition list (head at
 * +0x28). Each node is an 8-byte cell allocated from the BLB heap. */
typedef struct EntityDefNode {
    struct EntityDefNode *next; /* 0x0 */
    void *item;                 /* 0x4 */
} EntityDefNode;

typedef struct EntityDefListOwner {
    u8 pad[0x28];
    struct EntityDefNode *defList; /* 0x28 */
} EntityDefListOwner;

void AddToEntityDefList(EntityDefListOwner *owner, void *item) {
    EntityDefNode *n = (EntityDefNode *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);
    n->next = owner->defList;
    n->item = item;
    owner->defList = n;
}

/* Registers `entity` with both of the GameState's z-sorted lists in one go:
 * the AddToZOrderList body (tick list, +0x1C, ascending by +0x10) followed by
 * the AddToXPositionList body (render list, +0x20, descending by zOrder)
 * applied to the entity's sprite render context at +0x34. Both bodies are
 * emitted inline -- gcc 2.7.2 does not inline, so the ROM really does carry
 * the duplicated code. */
void AddEntityToSortedRenderList(u8 *listPtr, Entity *entity) {
    GameState *list = (GameState *)listPtr;
    EntityListNode *newNode;
    EntityListNode *node;
    EntityListNode *head;
    EntityListNode *prev;
    RenderListNode *rNewNode;
    RenderListNode *rNode;
    RenderListNode *rHead;
    RenderListNode *rPrev;
    BasicEntity *item;
    s32 align;
    s32 key;
    u8 inserted;

    head = list->tick_list_head;
    if (head == NULL) {
        newNode = (EntityListNode *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);
        list->tick_list_head = newNode;
        goto init;
    }
    node = head;
    prev = NULL;
    inserted = 0;
    key = entity->allocSize;
loop:
    if (node != NULL) {
        do {
            align = 8;
            if (node->entity->allocSize >= key) {
                newNode = (EntityListNode *)AllocateFromHeap(g_pBlbHeapBase, align, 1, 0);
                if (prev == NULL) {
                    list->tick_list_head = newNode;
                } else {
                    prev->next = newNode;
                }
                newNode->next = node;
                newNode->entity = entity;
                inserted = 1;
            } else {
                prev = node;
                node = node->next;
                goto loop;
            }
        } while (0);
    }
    if (inserted == 0) {
        newNode = (EntityListNode *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);
        prev->next = newNode;
    init:
        newNode->next = NULL;
        newNode->entity = entity;
    }

    rHead = (RenderListNode *)list->render_list_head;
    item = (BasicEntity *)entity->spriteContext;
    if (rHead == NULL) {
        rNewNode = (RenderListNode *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);
        list->render_list_head = (EntityListNode *)rNewNode;
        goto rinit;
    }
    rNode = rHead;
    rPrev = NULL;
    inserted = 0;
    key = item->zOrder;
rloop:
    if (rNode != NULL) {
        do {
            align = 8;
            if (rNode->item->zOrder <= key) {
                rNewNode = (RenderListNode *)AllocateFromHeap(g_pBlbHeapBase, align, 1, 0);
                if (rPrev == NULL) {
                    list->render_list_head = (EntityListNode *)rNewNode;
                } else {
                    rPrev->next = rNewNode;
                }
                rNewNode->next = rNode;
                rNewNode->item = item;
                inserted = 1;
            } else {
                rPrev = rNode;
                rNode = rNode->next;
                goto rloop;
            }
        } while (0);
    }
    if (inserted == 0) {
        rNewNode = (RenderListNode *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);
        rPrev->next = rNewNode;
    rinit:
        rNewNode->next = NULL;
        rNewNode->item = item;
    }
}

/* Object the layer inserters are handed by InitLayersAndTileState. It is NOT
 * an Entity: it carries the MenuEntityBase-shaped header (tick-list sort key
 * at +0x10) but +0x1C holds a pointer to the layer's sprite render context,
 * where a real Entity has renderMarker. Fields beyond the two the inserters
 * touch are unidentified. */
typedef struct LayerListEntry {
    /* 0x00 */ u8 fsmHeader[0x10];   /* tick/event {marker, callback} pairs */
    /* 0x10 */ s16 sortKey;          /* tick-list sort key */
    /* 0x12 */ s16 pad12;
    /* 0x14 */ u8 pad14[0x08];
    /* 0x1C */ BasicEntity *renderItem;
} LayerListEntry;

typedef struct LayerListNode {
    /* 0x00 */ struct LayerListNode *next;
    /* 0x04 */ LayerListEntry *item;
} LayerListNode;

/* Shared body of the "register with both z-sorted lists" entry points: the
 * AddToZOrderList body (tick list, +0x1C, ascending by the entry's +0x10 sort
 * key) followed by the AddToXPositionList body (render list, +0x20, descending
 * by BasicEntity.zOrder) applied to the entry's render context. Callers differ
 * only in where that render context hangs off the entry, which the entry type
 * carries as `renderItem`.
 *
 * The ROM emits this body verbatim at each site because gcc 2.7.2 does not
 * inline; sharing the source through a macro keeps the copies in lockstep,
 * since a macro is pure textual substitution and every expansion hands cc1 the
 * identical token stream -- the byte-match is guaranteed, not approximate. */
#define BLB_ADD_TO_SORTED_LISTS(NodeT, list, layer)                           \
    NodeT *newNode;                                                           \
    NodeT *node;                                                              \
    NodeT *head;                                                              \
    NodeT *prev;                                                              \
    RenderListNode *rNewNode;                                                 \
    RenderListNode *rNode;                                                    \
    RenderListNode *rHead;                                                    \
    RenderListNode *rPrev;                                                    \
    BasicEntity *item;                                                        \
    s32 align;                                                                \
    s32 key;                                                                  \
    u8 inserted;                                                              \
                                                                              \
    head = (NodeT *)list->tick_list_head;                                     \
    if (head == NULL) {                                                       \
        newNode = (NodeT *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);         \
        list->tick_list_head = (EntityListNode *)newNode;                     \
        goto init;                                                            \
    }                                                                         \
    node = head;                                                              \
    prev = NULL;                                                              \
    inserted = 0;                                                             \
    key = layer->sortKey;                                                     \
loop:                                                                         \
    if (node != NULL) {                                                       \
        do {                                                                  \
            align = 8;                                                        \
            if (node->item->sortKey >= key) {                                 \
                newNode = (NodeT *)AllocateFromHeap(g_pBlbHeapBase,           \
                                                    align, 1, 0);             \
                if (prev == NULL) {                                           \
                    list->tick_list_head = (EntityListNode *)newNode;         \
                } else {                                                      \
                    prev->next = newNode;                                     \
                }                                                             \
                newNode->next = node;                                         \
                newNode->item = layer;                                        \
                inserted = 1;                                                 \
            } else {                                                          \
                prev = node;                                                  \
                node = node->next;                                            \
                goto loop;                                                    \
            }                                                                 \
        } while (0);                                                          \
    }                                                                         \
    if (inserted == 0) {                                                      \
        newNode = (NodeT *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);         \
        prev->next = newNode;                                                 \
    init:                                                                     \
        newNode->next = NULL;                                                 \
        newNode->item = layer;                                                \
    }                                                                         \
                                                                              \
    rHead = (RenderListNode *)list->render_list_head;                         \
    item = layer->renderItem;                                                 \
    if (rHead == NULL) {                                                      \
        rNewNode =                                                            \
            (RenderListNode *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);      \
        list->render_list_head = (EntityListNode *)rNewNode;                  \
        goto rinit;                                                           \
    }                                                                         \
    rNode = rHead;                                                            \
    rPrev = NULL;                                                             \
    inserted = 0;                                                             \
    key = item->zOrder;                                                       \
rloop:                                                                        \
    if (rNode != NULL) {                                                      \
        do {                                                                  \
            align = 8;                                                        \
            if (rNode->item->zOrder <= key) {                                 \
                rNewNode =                                                    \
                    (RenderListNode *)AllocateFromHeap(g_pBlbHeapBase,        \
                                                       align, 1, 0);          \
                if (rPrev == NULL) {                                          \
                    list->render_list_head = (EntityListNode *)rNewNode;      \
                } else {                                                      \
                    rPrev->next = rNewNode;                                   \
                }                                                             \
                rNewNode->next = rNode;                                       \
                rNewNode->item = item;                                        \
                inserted = 1;                                                 \
            } else {                                                          \
                rPrev = rNode;                                                \
                rNode = rNode->next;                                          \
                goto rloop;                                                   \
            }                                                                 \
        } while (0);                                                          \
    }                                                                         \
    if (inserted == 0) {                                                      \
        rNewNode =                                                            \
            (RenderListNode *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);      \
        rPrev->next = rNewNode;                                               \
    rinit:                                                                    \
        rNewNode->next = NULL;                                                \
        rNewNode->item = item;                                                \
    }

void AddLayerToRenderList_Standard(GameState *list, LayerListEntry *layer) {
    BLB_ADD_TO_SORTED_LISTS(LayerListNode, list, layer)
}

void AddLayerToRenderList_Medium(GameState *list, LayerListEntry *layer) {
    BLB_ADD_TO_SORTED_LISTS(LayerListNode, list, layer)
}

void AddLayerToRenderList_Small(GameState *list, LayerListEntry *layer) {
    BLB_ADD_TO_SORTED_LISTS(LayerListNode, list, layer)
}

/* Entry type accepted by AddEntityToBothLists. Same shape as LayerListEntry
 * but its render context hangs at +0x20 rather than +0x1C; like that one it is
 * not a plain Entity (a real Entity has renderCallback at +0x20). */
typedef struct BothListsEntry {
    /* 0x00 */ u8 fsmHeader[0x10];   /* tick/event {marker, callback} pairs */
    /* 0x10 */ s16 sortKey;          /* tick-list sort key */
    /* 0x12 */ s16 pad12;
    /* 0x14 */ u8 pad14[0x0C];
    /* 0x20 */ BasicEntity *renderItem;
} BothListsEntry;

typedef struct BothListsNode {
    /* 0x00 */ struct BothListsNode *next;
    /* 0x04 */ BothListsEntry *item;
} BothListsNode;

void AddEntityToBothLists(GameState *list, BothListsEntry *entry) {
    BLB_ADD_TO_SORTED_LISTS(BothListsNode, list, entry)
}

/* Unlink the first tick-list node (head at GameState+0x1C; node = {next,
 * entity}) whose entity matches, free the 8-byte node. Returns 1 on hit. */
s32 RemoveFromTickList(u8 *gs, void *target) {
    u8 *prev = NULL;
    u8 *n = *(u8 **)(gs + 0x1C);

    while (n != NULL) {
        if (*(void **)(n + 4) == target) {
            if (prev == NULL) {
                *(u8 **)(gs + 0x1C) = *(u8 **)n;
            } else {
                *(u8 **)prev = *(u8 **)n;
            }
            FreeFromHeap(g_pBlbHeapBase, n, 8, 0);
            return 1;
        }
        prev = n;
        n = *(u8 **)n;
    }
    return 0;
}

/* Same unlink on the render list (head at GameState+0x20). */
s32 RemoveFromRenderList(u8 *gs, void *target) {
    u8 *prev = NULL;
    u8 *n = *(u8 **)(gs + 0x20);

    while (n != NULL) {
        if (*(void **)(n + 4) == target) {
            if (prev == NULL) {
                *(u8 **)(gs + 0x20) = *(u8 **)n;
            } else {
                *(u8 **)prev = *(u8 **)n;
            }
            FreeFromHeap(g_pBlbHeapBase, n, 8, 0);
            return 1;
        }
        prev = n;
        n = *(u8 **)n;
    }
    return 0;
}

/* Void variant on the update queue (head at +0x24). */
void RemoveEntityFromUpdateQueue(u8 *gs, void *target) {
    u8 *prev = NULL;
    u8 *n = *(u8 **)(gs + 0x24);

    while (n != NULL) {
        if (*(void **)(n + 4) == target) {
            if (prev == NULL) {
                *(u8 **)(gs + 0x24) = *(u8 **)n;
            } else {
                *(u8 **)prev = *(u8 **)n;
            }
            FreeFromHeap(g_pBlbHeapBase, n, 8, 0);
            return;
        }
        prev = n;
        n = *(u8 **)n;
    }
}

/* Inverse of BLB_ADD_TO_SORTED_LISTS: walk a list, unlink the first node whose
 * payload is `targetExpr`, and give the 8-byte cell back to the BLB heap. Like
 * the insert bodies this is emitted verbatim at every site, so it is shared as
 * a macro rather than a helper cc1 would never inline. */
#define BLB_UNLINK_FROM_LIST(headLv, targetExpr)                              \
    {                                                                         \
        EntityListNode *node = (EntityListNode *)(headLv);                    \
        EntityListNode *prev = NULL;                                          \
        while (node != NULL) {                                                \
            if ((void *)node->entity == (void *)(targetExpr)) {               \
                if (prev == NULL) {                                           \
                    (headLv) = node->next;                                    \
                } else {                                                      \
                    prev->next = node->next;                                  \
                }                                                             \
                FreeFromHeap(g_pBlbHeapBase, (u8 *)node, 8, 0);               \
                break;                                                        \
            }                                                                 \
            prev = node;                                                      \
            node = node->next;                                                \
        }                                                                     \
    }

/* Re-sorts an already-registered render item to a new z-order: unlink its node,
 * write the new key, then re-run the AddToXPositionList insert. The insert half
 * is spelled out rather than shared with BLB_ADD_TO_SORTED_LISTS because its
 * sort key comes from the argument instead of the item. */
void ChangeRenderZOrder(GameState *list, BasicEntity *item, s16 newZ) {
    RenderListNode *newNode;
    RenderListNode *node;
    RenderListNode *head;
    RenderListNode *prev;
    s32 align;
    s32 key;
    u8 inserted;

    BLB_UNLINK_FROM_LIST(list->render_list_head, item)
    item->zOrder = newZ;

    head = (RenderListNode *)list->render_list_head;
    if (head == NULL) {
        newNode = (RenderListNode *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);
        list->render_list_head = (EntityListNode *)newNode;
        goto init;
    }
    node = head;
    prev = NULL;
    inserted = 0;
    key = newZ;
loop:
    if (node != NULL) {
        do {
            align = 8;
            if (node->item->zOrder <= key) {
                newNode = (RenderListNode *)AllocateFromHeap(g_pBlbHeapBase, align, 1, 0);
                if (prev == NULL) {
                    list->render_list_head = (EntityListNode *)newNode;
                } else {
                    prev->next = newNode;
                }
                newNode->next = node;
                newNode->item = item;
                inserted = 1;
            } else {
                prev = node;
                node = node->next;
                goto loop;
            }
        } while (0);
    }
    if (inserted == 0) {
        newNode = (RenderListNode *)AllocateFromHeap(g_pBlbHeapBase, 8, 1, 0);
        prev->next = newNode;
    init:
        newNode->next = NULL;
        newNode->item = item;
    }
}

/* Drops `child` from every list the GameState holds it in -- the collision
 * queue (+0x24) and tick list (+0x1C) by identity, the render list (+0x20) by
 * its sprite render context -- then sends it the destruct notification (event
 * 3) through the {adjust, handler} vtable pair. */
void RemoveEntityFromAllLists(GameState *gs, Entity *child) {
    BlbEntityDestructVtable *vtable;
    void *renderItem;
    s16 adjust;

    BLB_UNLINK_FROM_LIST(gs->collision_list_head, child)
    /* Hoisted by hand: cc1 does not lift this load out of the loop, but the
     * ROM keeps it in the guard block alongside the head load. */
    renderItem = child->spriteContext;
    BLB_UNLINK_FROM_LIST(gs->render_list_head, renderItem)
    BLB_UNLINK_FROM_LIST(gs->tick_list_head, child)

    if (child != NULL) {
        vtable = (BlbEntityDestructVtable *)child->collisionVtable;
        adjust = vtable->adjust;
        vtable->notifyFn((u8 *)child + adjust, 3);
    }
}

/* Drains the GameState's tick list (+0x1C), freeing each 8-byte node back to
 * the BLB heap. The payload entities are not touched -- they are owned by the
 * other lists. Same body as ClearEntityDefList's second half, including the
 * heap-temp-before-next ordering that sinks the list-head store into the jal
 * delay slot. */
void ClearTickList(GameState *gs) {
    while (gs->tick_list_head != NULL) {
        EntityListNode *node = gs->tick_list_head;
        u8 *heap = g_pBlbHeapBase;
        EntityListNode *next = node->next;
        gs->tick_list_head = next;
        FreeFromHeap(heap, (u8 *)node, 8, 0);
    }
}

/* ClearTickList for the render list (+0x20). */
void FreeEntityListA(GameState *gs) {
    while (gs->render_list_head != NULL) {
        EntityListNode *node = gs->render_list_head;
        u8 *heap = g_pBlbHeapBase;
        EntityListNode *next = node->next;
        gs->render_list_head = next;
        FreeFromHeap(heap, (u8 *)node, 8, 0);
    }
}

/* ClearTickList for the collision/update queue (+0x24). */
void FreeEntityListB(GameState *gs) {
    while (gs->collision_list_head != NULL) {
        EntityListNode *node = gs->collision_list_head;
        u8 *heap = g_pBlbHeapBase;
        EntityListNode *next = node->next;
        gs->collision_list_head = next;
        FreeFromHeap(heap, (u8 *)node, 8, 0);
    }
}

/* Frees every node of the entity-def list at entity+0x28: each node's payload
 * (+0x4) first, then the 8-byte node itself, advancing the list head. */
void ClearEntityDefList(u8 *entity) {
    while (*(u8 **)(entity + 0x28) != NULL) {
        u8 *node = *(u8 **)(entity + 0x28);
        u8 *heap;
        u8 *next;
        FreeFromHeap(g_pBlbHeapBase, *(u8 **)(node + 4), 0, 0);
        /* heap temp first: sinks the list-head store into the jal delay slot */
        heap = g_pBlbHeapBase;
        next = *(u8 **)node;
        *(u8 **)(entity + 0x28) = next;
        FreeFromHeap(heap, node, 8, 0);
    }
}

/* Tears down all three of a GameState's entity lists. The render (+0x20) and
 * collision (+0x24) lists just have their nodes freed -- they hold borrowed
 * references. The tick list (+0x1C) owns its entities, so each live one gets
 * a destruct notification (event 3) through its vtable before its node goes
 * back to the heap. The third loop is written as a goto loop on purpose: cc1
 * rotates while/for to a bottom test, but the ROM keeps the top test with an
 * unconditional jump back. */
void FreeEntityLists(Entity *self) {
    GameState *gs = (GameState *)self;
    EntityListNode *node;
    Entity *entity;
    BlbEntityDestructVtable *vtable;
    s16 adjust;

    while (gs->render_list_head != NULL) {
        EntityListNode *n = gs->render_list_head;
        u8 *heap = g_pBlbHeapBase;
        EntityListNode *next = n->next;
        gs->render_list_head = next;
        FreeFromHeap(heap, (u8 *)n, 8, 0);
    }
    while (gs->collision_list_head != NULL) {
        EntityListNode *n = gs->collision_list_head;
        u8 *heap = g_pBlbHeapBase;
        EntityListNode *next = n->next;
        gs->collision_list_head = next;
        FreeFromHeap(heap, (u8 *)n, 8, 0);
    }
loop:
    if (gs->tick_list_head != NULL) {
        EntityListNode *next;
        node = gs->tick_list_head;
        next = node->next;
        gs->tick_list_head = next;
        entity = node->entity;
        if (entity->active != 0) {
            if (entity != NULL) {
                vtable = (BlbEntityDestructVtable *)entity->collisionVtable;
                adjust = vtable->adjust;
                vtable->notifyFn((u8 *)entity + adjust, 3);
            }
        }
        FreeFromHeap(g_pBlbHeapBase, (u8 *)node, 8, 0);
        goto loop;
    }
}

INCLUDE_ASM("build/cxx", CheckPointCollisionAndNotify); /* src/cxx/box_events.cc */

INCLUDE_ASM("build/cxx", DispatchEventToCollidingEntity); /* src/cxx/box_events.cc */

INCLUDE_ASM("build/cxx", BroadcastPointCollision); /* src/cxx/box_events.cc */

INCLUDE_ASM("build/cxx", BroadcastBoxCollision); /* src/cxx/box_events.cc */

INCLUDE_ASM("build/cxx", SendMessageToPlayer); /* src/cxx/level_lists.cc */

INCLUDE_ASM("build/cxx", SendMessageToPlayerVariant); /* src/cxx/level_lists.cc */

INCLUDE_ASM("build/cxx", TestPointAgainstEntities); /* src/cxx/level_lists.cc */

INCLUDE_ASM("build/cxx", CheckBoxCollision); /* src/cxx/box_events.cc */

INCLUDE_ASM("build/cxx", GetCameraSpeedSlow); /* src/cxx/camera.cc */

INCLUDE_ASM("build/cxx", GetCameraSpeedFalling); /* src/cxx/camera.cc */

INCLUDE_ASM("build/cxx", GetCameraSpeedMoving); /* src/cxx/camera.cc */

INCLUDE_ASM("build/cxx", UpdateCameraPositionSmooth); /* src/cxx/camera.cc */

INCLUDE_ASM("build/cxx", SetCameraPositionDirect); /* src/cxx/camera.cc */

/* Look up the collision-attribute byte for the tile containing world pixel
 * (px,py): convert to tile coords, offset by the map origin (+0x6C/+0x6E),
 * bounds-check against the map size (+0x70/+0x72), and index the attribute
 * grid at +0x68. Returns 0 when out of bounds or no grid is loaded. */
s32 GetTileAttributeAtPosition(u8 *gs, s16 px, s16 py) {
    u8 *attr;
    u8 *row;
    s32 sx, sy;
    s16 tx, ty, w;

    attr = *(u8 **)(gs + 0x68);
    if (attr == NULL) {
        goto out_of_bounds;
    }
    sx = px >> 4;
    sy = py >> 4;
    tx = sx - *(u16 *)(gs + 0x6C);
    ty = sy - *(u16 *)(gs + 0x6E);
    if (tx < 0) {
        goto out_of_bounds;
    }
    w = *(s16 *)(gs + 0x70);
    if (tx >= w) {
        goto out_of_bounds;
    }
    if (ty < 0) {
        return 0;
    }
    if (ty >= *(s16 *)(gs + 0x72)) {
        goto out_of_bounds;
    }
    row = attr + ty * w;
    return row[tx];
out_of_bounds:
    return 0;
}

INCLUDE_ASM("build/cxx", SpawnOnScreenEntities); /* src/cxx/spawn_near.cc */

INCLUDE_ASM("build/cxx", CleanupDeadEntities); /* src/cxx/level_lists.cc */

/* Screen-bounds cull test: returns 1 if the entity's world position
 * (+0x44/+0x46) is more than 16px outside the box (x1,y1,x2,y2 s16 quad),
 * using the screen w/h pair at *g_pBlbHeapBase for the far edges. */
s32 IsEntityOffScreen_EntityLoop(u8 *e, s16 *box) {
    s32 result;
    s16 x, y;
    s16 *scr;

    result = 0;
    x = *(s16 *)(e + 0x44);
    if (box[2] < x - 0x10) goto offscreen;
    scr = (s16 *)g_pBlbHeapBase;
    if (x + scr[0] + 0x10 < box[0]) goto offscreen;
    y = *(s16 *)(e + 0x46);
    if (box[3] < y - 0x10) goto offscreen;
    if (y + scr[1] + 0x10 < box[1]) {
    offscreen:
        result = 1;
    }
    return result;
}

/* CheckTriggerZoneCollision @ 0x800245BC — point-in-rect scan of the entity's
 * trigger-zone array (base +0x74, count +0x78; 0x10-byte entries: s16
 * xMin,yMin,xMax,yMax + two s32 payloads), returns 1 + payloads on first hit.
 * Body derived, but the ROM keeps TWO induction pointers (base t0 and base+0xC
 * a1 with negative offsets) and hoists the count!=0 test into the loop head;
 * single-pointer C restructures the loop (different size, shifts downstream).
 * Permuter/two-IV territory — shelved. */
INCLUDE_ASM("build/cxx", CheckTriggerZoneCollision); /* src/cxx/level_lists.cc */

/* Marks the level background colour as valid (+0x130 = 1) and copies the RGB
 * triple from the level's tile header into the entity at +0x131..+0x133. */
void LoadBGColorFromTileHeader(u8 *entity) {
    u8 *hdr = GetTileHeaderPtr((LevelDataContext *)(entity + 0x84));
    entity[0x130] = 1;
    entity[0x131] = hdr[0];
    entity[0x132] = hdr[1];
    entity[0x133] = hdr[2];
}

extern u8 *GetSecondaryColorPtr(LevelDataContext *ctx);

/* Copies the level's secondary RGB triple from the tile header (via
 * GetSecondaryColorPtr) into the entity at +0x127..+0x129. Sibling of
 * LoadBGColorFromTileHeader, but with no "valid" flag byte. */
void LoadSecondaryColorFromTileHeader(u8 *entity) {
    u8 *ptr = GetSecondaryColorPtr((LevelDataContext *)(entity + 0x84));
    entity[0x127] = ptr[0];
    entity[0x128] = ptr[1];
    entity[0x129] = ptr[2];
}

/* Fetches the tile spawn coordinates for this level and converts them to
 * pixel-space entity spawn position: x = (tileX << 4) + 8 (tile centre),
 * y = (tileY << 4) + 15 (tile bottom). */
void InitPlayerSpawnPosition(u8 *entity) {
    u16 pos[2];
    GetSpawnPosition((u8 *)pos, (LevelDataContext *)(entity + 0x84));
    *(s16 *)(entity + 0x116) = (pos[0] << 4) + 8;
    *(s16 *)(entity + 0x118) = (pos[1] << 4) + 0xF;
}

INCLUDE_ASM("build/cxx", InitLayersAndTileState); /* src/cxx/level_layers.cc */

INCLUDE_ASM("build/cxx", InitTileAttributeState); /* src/cxx/level_lists.cc */

INCLUDE_ASM("build/cxx", LoadEntitiesFromAsset501); /* src/cxx/level_lists.cc */

INCLUDE_ASM("build/cxx", InitAnimatedTileEntities); /* src/cxx/level_lists.cc */

INCLUDE_ASM("build/cxx", AddPreInitEntitiesToList); /* src/cxx/level_lists.cc */

INCLUDE_ASM("build/cxx", LoadTileDataToVRAM); /* src/cxx/tile_loading.cc */

extern u8 *GetTilemapLayerDataPtr(LevelDataContext *ctx, u16 layer_idx);
extern u16 GetTilemapLayerWidth(LevelDataContext *ctx, u16 layer_idx);

/* Resolves the spawn tilemap layer: writes the layer's data pointer to *outPtr
 * and its width to *outWidth, reading from the level context embedded at +0x84. */
void GetEntitySpawnData(u8 *base, u32 layerIndex, u8 **outPtr, u16 *outWidth) {
    *outPtr = GetTilemapLayerDataPtr((LevelDataContext *)(base + 0x84), (u16)layerIndex);
    *outWidth = GetTilemapLayerWidth((LevelDataContext *)(base + 0x84), (u16)layerIndex);
}

extern void CopyTilemapLayerIndex(void *dst, void *src, u16 layerIndex);

/* Copies the tilemap layer index for `layerIndex` from the level's tilemap
 * region (src + 0x84) into the destination entity, returning it. */
void *SetEntitySpawnData(void *dst, void *src, u32 layerIndex) {
    CopyTilemapLayerIndex(dst, (u8 *)src + 0x84, (u16)layerIndex);
    return dst;
}

/* Maps a facing/direction code to the horizontal glide-spawn offset stored in
 * GameState.glide_boss_state_x: 0 -> centred, 1 -> left (-0x30), 2 -> right
 * (+0x30). Any other value leaves the field untouched. */
void SetSpawnOffsetGroup1(GameState *gs, u8 dir) {
    switch (dir) {
    case 0:
        gs->glide_boss_state_x = 0;
        break;
    case 1:
        gs->glide_boss_state_x = -0x30;
        break;
    case 2:
        gs->glide_boss_state_x = 0x30;
        break;
    }
}

/* Vertical counterpart of SetSpawnOffsetGroup1: maps the direction code to
 * GameState.glide_boss_state_y (0 / -0x30 / +0x30). */
void SetSpawnOffsetGroup2(GameState *gs, u8 dir) {
    switch (dir) {
    case 0:
        gs->glide_boss_state_y = 0;
        break;
    case 1:
        gs->glide_boss_state_y = -0x30;
        break;
    case 2:
        gs->glide_boss_state_y = 0x30;
        break;
    }
}

extern u8 GetCurrentLevelAssetIndex(LevelDataContext *ctx);
extern char *GetCurrentLevelDisplayName(LevelDataContext *ctx);

/* Thin GameState wrapper: resolves the asset index of the current level from
 * the LevelDataContext embedded at GameState+0x84. */
u8 GetLevelAssetIndexFromGameState(GameState *gs) {
    return GetCurrentLevelAssetIndex(&gs->level_context);
}

/* GameState wrapper: fetches the current level's display name string from the
 * embedded LevelDataContext. */
char *GetLevelNameFromGameState(GameState *gs) {
    return GetCurrentLevelDisplayName(&gs->level_context);
}

extern u8 GetCurrentStageIndex(LevelDataContext *ctx);

u8 GetStageIndexFromGameState(GameState *gs) {
    return GetCurrentStageIndex(&gs->level_context);
}

/* The rest of GameState's accessors. The original inlined them everywhere, so
 * these copies are never called; they do show each field's type and use. */
typedef struct { s16 x, y; } GsPoint;
typedef struct { s16 x, y, w, h; } GsRect;

LevelDataContext *GetGameStateLevelContext(GameState *gs) {
    return &gs->level_context;
}

u8 GetGameStateLayer1TintB(GameState *gs) {
    return gs->layer1_tint_b;
}

u8 GetGameStateLayer1TintG(GameState *gs) {
    return gs->layer1_tint_g;
}

u8 GetGameStateLayer1TintR(GameState *gs) {
    return gs->layer1_tint_r;
}

u8 GetGameStateLayer0TintB(GameState *gs) {
    return gs->layer0_tint_b;
}

u8 GetGameStateLayer0TintG(GameState *gs) {
    return gs->layer0_tint_g;
}

u8 GetGameStateLayer0TintR(GameState *gs) {
    return gs->layer0_tint_r;
}

void SetGameStateGlideBossFlag(GameState *gs, u8 value) {
    gs->glide_boss_flag = value;
}

u32 GetGameStateWorldScale(GameState *gs) {
    return gs->camera_scroll_speed;
}

void SetGameStateWorldScale(GameState *gs, u32 value) {
    gs->camera_scroll_speed = value;
}

void StartScreenShakeFrom20(GameState *gs) {
    *(u8 *)&gs->screen_shake_index = 0x14;
}

void StartScreenShakeFrom29(GameState *gs) {
    *(u8 *)&gs->screen_shake_index = 0x1D;
}

GsPoint GetGameStateSpawnPoint(GameState *gs) {
    return *(GsPoint *)&gs->spawn_x;
}

void SetGameStateSpawnPoint(GameState *gs, GsPoint point) {
    *(GsPoint *)&gs->spawn_x = point;
}

void SetGameStateFrameCounter(GameState *gs, u32 value) {
    gs->frame_counter = value;
}

u32 GetGameStateFrameCounter(GameState *gs) {
    return gs->frame_counter;
}

void SetGameStateEntityTypeTable(GameState *gs, void *table, u16 count) {
    gs->entity_callback_table = table;
    gs->entity_type_count = count;
}

void SetGameStateTileCollision(GameState *gs, void *tiles, GsRect area) {
    gs->tile_collision_data_ptr = tiles;
    *(GsRect *)&gs->tile_collision_offset_x = area;
}

void SetGameStatePlayerHitbox(GameState *gs, s16 width, s16 yOffset) {
    gs->player_hitbox_width = width;
    gs->player_hitbox_y_offset = yOffset;
}

void SetGameStateCameraFollowDirection(GameState *gs, u8 value) {
    gs->camera_follow_direction = value;
}

void SetGameStateCameraModeFlags(GameState *gs, u8 value) {
    gs->camera_mode_flags = value;
}

void SetGameStateBounceActive(GameState *gs, u8 value) {
    gs->bounce_active_flag = value;
}

void *GetGameStateSubject(GameState *gs) {
    return gs->player_entity_alt;
}

void SetGameStateSubject(GameState *gs, void *entity) {
    gs->player_entity_alt = entity;
}

void SetGameStatePlayer(GameState *gs, void *entity) {
    gs->player_entity_ptr = entity;
}

s32 GetGameStateCameraLimitY(GameState *gs) {
    return gs->camera_limit_y;
}

s32 GetGameStateCameraLimitX(GameState *gs) {
    return gs->camera_limit_x;
}

void SetGameStateCameraLimitY(GameState *gs, s16 value) {
    gs->camera_limit_y = value;
}

void SetGameStateCameraLimitX(GameState *gs, s16 value) {
    gs->camera_limit_x = value;
}

s32 GetGameStateCameraY(GameState *gs) {
    return gs->camera_y;
}

s32 GetGameStateCameraX(GameState *gs) {
    return gs->camera_x;
}

void SetGameStateCameraY(GameState *gs, s16 value) {
    gs->camera_y = value;
}

void SetGameStateCameraX(GameState *gs, s16 value) {
    gs->camera_x = value;
}

EntityListNode *GetGameStateCollisionList(GameState *gs) {
    return gs->collision_list_head;
}

void GameStateEmpty1(GameState *gs) {
}

void GameStateEmpty2(GameState *gs) {
}

/* Forward decl: the size argument is currently ignored by the callee body. */
extern void FreeEntityNoTeardown_80025964(u8 *entity, s32 size);

/* Level-teardown destructor: installs the level-destroy vtable at +0x18, then
 * (when the caller requests it via bit 0) frees the entity's storage. */
void EntityDestructor_Simple2(Entity *e, u32 flags) {
    *(u8 **)((u8 *)e + 0x18) = g_EntityVtable_LevelDestroy;
    if (flags & 1) {
        FreeEntityNoTeardown_80025964((u8 *)e, 0x1C);
    }
}

/* Returns an entity's backing storage to the BLB heap without running any
 * teardown/destructor logic first. `size` is accepted for call-site symmetry
 * but is not consulted by the free path. */
void FreeEntityNoTeardown_80025964(u8 *entity, s32 size) {
    FreeFromHeap(g_pBlbHeapBase, entity, 0, 0);
}

/* .data migration (Phase 4): pooled-blob island carved to this TU's .o(.data). */
u8 D_8009B038[60] asm("D_8009B038") = {
    0x00, 0x00, 0xFF, 0xFF, 0x00, 0x00, 0x01, 0x00,
    0x01, 0x00, 0xFF, 0xFF, 0xFE, 0xFF, 0x00, 0x00,
    0x02, 0x00, 0x02, 0x00, 0x01, 0x00, 0xFF, 0xFF,
    0xFD, 0xFF, 0xFE, 0xFF, 0x00, 0x00, 0x02, 0x00,
    0x04, 0x00, 0x02, 0x00, 0x00, 0x00, 0xFE, 0xFF,
    0xFD, 0xFF, 0xFA, 0xFF, 0xFF, 0xFF, 0x01, 0x00,
    0x04, 0x00, 0x08, 0x00, 0x02, 0x00, 0xFF, 0xFF,
    0xFE, 0xFF, 0xFB, 0xFF,
};
u8 D_8009B074[72] asm("D_8009B074") = {
    0x00, 0x00, 0x01, 0x00, 0x00, 0x80, 0x01, 0x00,
    0x00, 0x80, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00,
    0x00, 0x00, 0x02, 0x00, 0x00, 0x80, 0x02, 0x00,
    0x00, 0x80, 0x02, 0x00, 0x00, 0x00, 0x03, 0x00,
    0x00, 0x00, 0x03, 0x00, 0x00, 0x80, 0x03, 0x00,
    0x00, 0x00, 0x04, 0x00, 0x00, 0x80, 0x04, 0x00,
    0x00, 0x00, 0x05, 0x00, 0x00, 0x80, 0x05, 0x00,
    0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x07, 0x00,
    0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x09, 0x00,
};
u8 D_8009B0BC[72] asm("D_8009B0BC") = {
    0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00,
    0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x05, 0x00,
    0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x0A, 0x00,
    0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x0A, 0x00,
    0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x0A, 0x00,
    0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x0A, 0x00,
    0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x0A, 0x00,
    0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x0A, 0x00,
    0x00, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x0A, 0x00,
};
u8 D_8009B104[64] asm("D_8009B104") = {
    0x00, 0x00, 0x01, 0x00, 0x00, 0x80, 0x01, 0x00,
    0x00, 0x00, 0x02, 0x00, 0x00, 0x40, 0x02, 0x00,
    0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x03, 0x00,
    0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00,
    0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x05, 0x00,
    0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x06, 0x00,
    0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x07, 0x00,
    0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x08, 0x00,
};
