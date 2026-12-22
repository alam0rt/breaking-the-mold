/* The warped grid's destructor, for the PC port. The ROM build uses the C++
 * version in src/cxx/warped_grid.cc; this is the matched C body that
 * src/effects.c had before. */
#include "common.h"
#include "functions.h"
#include "globals.h"
#include "Game/entity.h"
#include "Game/effect_entities.h"

extern void *GRID_DISTORTION_EVENT_VTABLE asm("D_80010A30");
extern void FreeTextureResource(Entity *e, s32 mode);

void DestroyGridDistortionEffect(GridDistortionResourceEntity *e, s32 flags) {
    e->eventVtable = &GRID_DISTORTION_EVENT_VTABLE;
    FreeFromHeap(g_pBlbHeapBase, e->gridData0, 0, 0);
    FreeFromHeap(g_pBlbHeapBase, e->gridData1, 0, 0);
    FreeTextureResource((Entity *)e, 0);
    if (flags & 1) {
        FreeFromHeap(g_pBlbHeapBase, e, 0, 0);
    }
}
