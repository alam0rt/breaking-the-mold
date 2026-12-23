/*
 * Giving memory back to the heap. Free runs are kept in address order, and a
 * freed block joins the run before or after it when they touch.
 */
#include "screen.hh"
extern "C" void FreeFromHeap(Screen *heap, void *p, u32 size, u8 sized) {
    u8 *at = (u8 *)p - 4;
    u16 blocks;
    s32 got;
    if (sized) blocks = (size + 19) >> 4;
    else blocks = *(u16 *)at;
    u8 *end = at + blocks * 16;
    u16 before = 0xFFFF;
    *(u32 *)at = 0;
    u16 run = heap->firstRun;
    while (run != 0xFFFF && end >= heap->runs[run].at) {
        if (at == heap->runs[run].at + heap->runs[run].units * 16) {
            heap->runs[run].units += blocks;
            heap->unitsLeft += blocks;
            got = heap->runs[run].next;
            u16 next = got;
            if (next != 0xFFFF && end == heap->runs[next].at) {
                heap->runs[run].units += heap->runs[next].units;
                heap->runs[run].next = heap->runs[next].next;
                heap->runs[next].next = heap->spareRun;
                heap->spareRun = next;
            }
            return;
        }
        if (end == heap->runs[run].at) {
            heap->runs[run].at = at;
            heap->runs[run].units += blocks;
            heap->unitsLeft += blocks;
            return;
        }
        before = run;
        run = heap->runs[run].next;
    }
    got = heap->spareRun;
    if ((u16)got == 0xFFFF) return;
    heap->spareRun = heap->runs[(u16)got].next;
    heap->runs[(u16)got].at = at;
    heap->runs[(u16)got].units = blocks;
    heap->unitsLeft += blocks;
    run = got;
    if (before != 0xFFFF) {
        heap->runs[(u16)got].next = heap->runs[before].next;
        heap->runs[before].next = run;
    } else {
        heap->runs[(u16)got].next = heap->firstRun;
        heap->firstRun = run;
    }
}
