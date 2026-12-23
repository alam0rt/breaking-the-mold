#include "game.hh"

/* The palette-group fields of GameState (the function name is a wrong guess). */
struct PaletteGroups { u8 p00[0x110]; EntityBase **list; u8 count; };

extern "C" {
void RemoveFromZOrderList(PaletteGroups *z) {
    for (s16 i = 0; i < z->count; i++) delete z->list[i];
    if (z->list) {
        FreeFromHeap(g_pBlbHeapBase, z->list, 0, 0);
        z->list = 0;
        z->count = 0;
    }
}
}

extern "C" void RemoveEntityFromAllLists(World *gs, EntityBase *e);

void World::ProcessRemoval() {
    if (!pendingRemoval) return;
    if (!pendingDrawable) {
        RemoveEntityFromAllLists(this, pendingRemoval);
    } else {
        RemoveEntityFromUpdateQueue(this, pendingRemoval);
        if (pendingDrawable != (void *)1) RemoveFromRenderList(this, pendingDrawable);
        RemoveFromTickList(this, pendingRemoval);
        delete pendingRemoval;
    }
    pendingRemoval = 0;
    pendingDrawable = 0;
}

/* A child can request its own removal during Flush. Advance before unlinking. */
void World::Flush() {
    TickNode *n = ticking;
    while (n) {
        n->entity->Flush();
        n = n->next;
        ProcessRemoval();
    }
}

void World::PlaceEntities() {
    for (TickNode *n = ticking; n; n = n->next) n->entity->Place();
}
