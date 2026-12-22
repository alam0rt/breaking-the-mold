/*
 * Giving memory back to the heap. Free runs are kept in address order, and a
 * freed block joins the run before or after it when they touch.
 */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef int s32;
struct FreeRun { u32 at; u16 blocks, next; };
struct Heap { u8 p00[0xA320]; FreeRun runs[101]; u16 first, spare, blocksLeft; }; /* A648 .. A64C */
extern "C" void FreeFromHeap(Heap *heap, void *p, u32 size, u8 sized) {
    u32 at = (u32)p - 4;
    u16 blocks;
    s32 got;
    if (sized) blocks = (size + 19) >> 4;
    else blocks = *(u16 *)at;
    u32 end = at + blocks * 16;
    u16 before = 0xFFFF;
    *(u32 *)at = 0;
    u16 run = heap->first;
    while (run != 0xFFFF && end >= heap->runs[run].at) {
        if (at == heap->runs[run].at + heap->runs[run].blocks * 16) {
            heap->runs[run].blocks += blocks;
            heap->blocksLeft += blocks;
            got = heap->runs[run].next;
            u16 next = got;
            if (next != 0xFFFF && end == heap->runs[next].at) {
                heap->runs[run].blocks += heap->runs[next].blocks;
                heap->runs[run].next = heap->runs[next].next;
                heap->runs[next].next = heap->spare;
                heap->spare = next;
            }
            return;
        }
        if (end == heap->runs[run].at) {
            heap->runs[run].at = at;
            heap->runs[run].blocks += blocks;
            heap->blocksLeft += blocks;
            return;
        }
        before = run;
        run = heap->runs[run].next;
    }
    got = heap->spare;
    if ((u16)got == 0xFFFF) return;
    heap->spare = heap->runs[(u16)got].next;
    heap->runs[(u16)got].at = at;
    heap->runs[(u16)got].blocks = blocks;
    heap->blocksLeft += blocks;
    run = got;
    if (before != 0xFFFF) {
        heap->runs[(u16)got].next = heap->runs[before].next;
        heap->runs[before].next = run;
    } else {
        heap->runs[(u16)got].next = heap->first;
        heap->first = run;
    }
}
