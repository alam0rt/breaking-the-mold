#include "layers.hh"


void World::FreePalettes() {
    for (s16 i = 0; i < paletteCount; i++) delete (EntityBase *)palettes[i];
    if (palettes) {
        FreeFromHeap(g_pBlbHeapBase, palettes, 0, 0);
        palettes = 0;
        paletteCount = 0;
    }
}

void World::ProcessRemoval() {
    if (!removing) return;
    if (!removingShape) {
        RemoveEntityFromAllLists((GameState *)this, removing);
    } else {
        RemoveEntityFromUpdateQueue(this, removing);
        if (removingShape != (Drawable *)1) RemoveFromRenderList(this, removingShape);
        RemoveFromTickList(this, removing);
        delete removing;
    }
    removing = 0;
    removingShape = 0;
}

/* A child can request its own removal during Flush. Advance before unlinking. */
void World::Flush() {
    TickNode *n = ticking;
    while (n) {
        n->item->Flush();
        n = n->next;
        ProcessRemoval();
    }
}

void World::PlaceEntities() {
    for (TickNode *n = ticking; n; n = n->next) n->item->Place();
}
