/*
 * The heap that everything is made on.
 */
#ifndef HEAP_HH
#define HEAP_HH
#include "types.hh"

struct Screen;
extern "C" {
extern Screen *g_pBlbHeapBase;
void *AllocateFromHeap(Screen *heap, s32 size, s32 count, s32 mode);
void FreeFromHeap(Screen *heap, void *p, s32 a, s32 b);
}
#define HEAP_NEW void *operator new(u32 size) { return AllocateFromHeap(g_pBlbHeapBase, size, 1, 0); }
#define HEAP_DELETE HEAP_NEW \
    void operator delete(void *p) { FreeFromHeap(g_pBlbHeapBase, p, 0, 0); }

#endif
