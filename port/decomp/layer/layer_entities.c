/*
 * Plain C versions, for the PC port, of the base constructor and the layer
 * destructors. The PSX build takes these from src/cxx (entity_core.cc and
 * anim_layers.cc).
 */
#include "common.h"
#include "functions.h"
#include "Game/fsm_dispatch.h"
#include "Game/entity.h"
#include "Game/anim_entities.h"

extern u8 *g_pBlbHeapBase;
extern u8 g_EntityVtable_Destroyed[];
extern u8 g_EntityVtable_ResourceType1[];
extern u8 g_EntityVtable_ResourceType2[];
extern u8 g_EntityVtable_ResourceType3[];
extern u8 g_EntityVtable_ResourceType4[];
extern void FreeMultiAllocResource(u8 *ptr, s32 type);
extern void FreeResourceType2(u8 *ptr, s32 type);
extern void FreeResourceType3(u8 *ptr, s32 type);

void *InitMenuEntityWithVtable(void *entity, s32 zOrder) {
    MenuEntityBase *e = entity;

    /* fence: keep the `li 1` for `active` below the tick-slot stores */
    do {
        e->vtable = g_EntityVtable_Destroyed;
        e->tickMarker = 0;
        e->tickMarkerHi = 0;
    } while (0);
    e->tickCallback = NULL;
    e->eventMarker = 0;
    e->eventMarkerHi = 0;
    e->eventCallback = NULL;
    e->zOrder = zOrder;
    e->active = 1;
    e->reserved12 = 0;
    return e;
}

void EntityDestructor_FreeMultiAlloc(LayerResourceEntity *entity, s32 flags) {
    u8 *resource;
    resource = entity->resource;
    entity->collisionVtable = (s32)g_EntityVtable_ResourceType1;
    if (resource) {
        FreeMultiAllocResource(resource, 3);
    }
    entity->collisionVtable = (s32)g_EntityVtable_Destroyed;
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_FreeResourceType2(LayerResourceEntity *entity, s32 flags) {
    u8 *resource;
    resource = entity->resource;
    entity->collisionVtable = (s32)g_EntityVtable_ResourceType2;
    if (resource) {
        FreeResourceType2(resource, 3);
    }
    entity->collisionVtable = (s32)g_EntityVtable_Destroyed;
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void EntityDestructor_FreeResourceType3(LayerResourceEntity *entity, s32 flags) {
    u8 *resource;
    resource = entity->resource;
    entity->collisionVtable = (s32)g_EntityVtable_ResourceType3;
    if (resource) {
        FreeResourceType3(resource, 3);
    }
    entity->collisionVtable = (s32)g_EntityVtable_Destroyed;
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}

void FreeResourceType4(LayerResourceEntity *entity, s32 flags) {
    u8 *resource;
    resource = entity->renderContext;
    entity->collisionVtable = (s32)g_EntityVtable_ResourceType4;
    if (resource) {
        FreeFromHeap(g_pBlbHeapBase, resource, 0, 0);
    }
    entity->collisionVtable = (s32)g_EntityVtable_Destroyed;
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, (u8 *)entity, 0, 0);
    }
}
