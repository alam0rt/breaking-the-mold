/*
 * The game's own heap: a list of free runs of 16-byte blocks. The first word
 * of what is handed out holds its size.
 */
#include "screen.hh"
extern "C" void *AllocateFromHeap(Screen *heap, u32 size, u32 count, u8 keep) {
    size *= count;
    size = (size + 19) >> 4;
    u16 at = heap->firstRun;
    u16 before = 0xFFFF;
    while (at != 0xFFFF) {
        if (heap->runs[at].units >= size) {
            if (!keep) *(u32 *)heap->runs[at].at = size;
            u8 *p = heap->runs[at].at;
            heap->runs[at].at = p + size * 16;
            heap->runs[at].units -= size;
            heap->unitsLeft -= size;
            u8 *out = p + 4;
            if (heap->unitsLeft < heap->lowest) heap->lowest = heap->unitsLeft;
            if (heap->runs[at].units == 0) {
                if (before == 0xFFFF) heap->firstRun = heap->runs[at].next;
                else heap->runs[before].next = heap->runs[at].next;
                heap->runs[at].next = heap->spareRun;
                heap->spareRun = at;
            }
            return out;
        }
        before = at;
        at = heap->runs[at].next;
    }
    return 0;
}
