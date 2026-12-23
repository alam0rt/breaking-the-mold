/*
 * The game's own heap: a list of free runs of 16-byte blocks. The first word
 * of what is handed out holds its size.
 */
typedef unsigned char u8; typedef unsigned short u16; typedef int s32; typedef unsigned int u32;
struct FreeRun { u8 *at; u16 size, next; };
struct Heap {
    u8 p00[0xA320]; FreeRun runs[101];      /* A320 */
    u16 first, spare, available, lowest;    /* A648 */
};
extern "C" void *AllocateFromHeap(Heap *heap, u32 size, u32 count, u8 keep) {
    size *= count;
    size = (size + 19) >> 4;
    u16 at = heap->first;
    u16 before = 0xFFFF;
    while (at != 0xFFFF) {
        if (heap->runs[at].size >= size) {
            if (!keep) *(u32 *)heap->runs[at].at = size;
            u8 *p = heap->runs[at].at;
            heap->runs[at].at = p + size * 16;
            heap->runs[at].size -= size;
            heap->available -= size;
            u8 *out = p + 4;
            if (heap->available < heap->lowest) heap->lowest = heap->available;
            if (heap->runs[at].size == 0) {
                if (before == 0xFFFF) heap->first = heap->runs[at].next;
                else heap->runs[before].next = heap->runs[at].next;
                heap->runs[at].next = heap->spare;
                heap->spare = at;
            }
            return out;
        }
        before = at;
        at = heap->runs[at].next;
    }
    return 0;
}
