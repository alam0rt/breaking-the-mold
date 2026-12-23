/*
 * Finding room in video memory for a picture.
 */
typedef unsigned char u8; typedef short s16; typedef unsigned short u16; typedef int s32;
struct Cell { u16 x, y; };
struct VramRect { s16 x, y, w, h; };
struct VramHeap { u16 x, y; };
static inline s32 Cells(s32 v) { return (v + 15) / 16; }
extern "C" {
u8 FindVRAMSlotBySize(VramHeap *heap, Cell *at, u8 w, u8 h);
u8 AllocateVRAMSlotAligned(VramHeap *heap, Cell *at, u8 w, u8 h, s32 mode);
u8 GetMaxVRAMSlotSize(VramHeap *heap);
u8 AllocateVRAMSlot(VramHeap *heap, VramRect *r, u8 depth, s16 w, s16 h) {
    Cell at;
    if (depth == 0) r->w = (((w + 1) >> 2) + 1) & ~1;
    else if (depth == 1) r->w = (((w + 1) >> 1) + 1) & ~1;
    else r->w = (w + 1) & ~1;
    r->h = h;
    u8 across = Cells(r->w * 2);
    u8 down = Cells(h);
    u8 found = FindVRAMSlotBySize(heap, &at, across, down);
    if (!found) {
        found = AllocateVRAMSlotAligned(heap, &at, across, down, depth);
        if (!found) {
            u8 most = GetMaxVRAMSlotSize(heap);
            for (u8 n = across + 1; n <= most && !found; n++) found = FindVRAMSlotBySize(heap, &at, n, down);
        }
    }
    if (found) {
        r->x = heap->x + at.x * 8;
        r->y = at.y * 16 + 256;
        return 1;
    }
    return 0;
}
}
