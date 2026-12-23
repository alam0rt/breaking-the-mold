/*
 * The start of the two allocators: main memory, handed out in units of 16
 * bytes, and texture memory, handed out in columns.
 */
typedef unsigned char u8; typedef signed char s8; typedef short s16; typedef unsigned short u16; typedef int s32; typedef unsigned int u32;
struct VramSlot { u16 rows; u8 freeRows, next, width, p5; };
struct Block { s32 *start; u16 units, next; };
struct VramRect { s16 x, y, w, h; };
struct SlotPlace { u16 x, y; };
struct Heaps {
    s16 w, h; u8 p04[0xA08C - 4];
    VramSlot slots[88];                     /* A08C */
    u8 first, columns, columnsLeft, p29F;   /* A29C */
    u8 p2A0[0x80];
    Block blocks[100];                      /* A320 */
    s32 *start; u32 size;                   /* A640 */
    u16 firstBlock;                         /* A648 */
};
static inline void Fill(s32 *start, u32 size, s32 fill) {
    s32 *end = (s32 *)((u8 *)start + size);
    for (s32 *p = start; p != end; p++) *p = fill;
}
extern "C" {
void FreeAndCoalesceVRAMSlot(Heaps *h, SlotPlace at, u8 rows);

void FreeVRAMSlot(Heaps *h, VramRect r) {
    u8 rows = (r.h + 15) / 16;
    SlotPlace at;
    at.x = (r.x - h->w) >> 3;
    at.y = (r.y - 256) >> 4;
    FreeAndCoalesceVRAMSlot(h, at, rows);
}
void InitHeapConfig(Heaps *h, s32 *start, u32 size) {
    h->start = start;
    if (size >> 4 <= 0xFFFF) h->size = size;
    else h->size = 0xFFFF0;
}
void func_80014928(Heaps *h, s32 fill) {
    s32 *end = (s32 *)((u8 *)h->start + h->size);
    for (s32 *p = h->start; p != end; p++) *p = fill;
}
/* Fills what is free. */
void ClearHeapBlocks(Heaps *h, s32 fill) {
    u16 i = h->firstBlock;
    while (i != 0xFFFF) {
        Fill(h->blocks[i].start, h->blocks[i].units * 16, fill);
        i = h->blocks[i].next;
    }
}
void InitVRAMSlotArray(Heaps *h) {
    u8 rows;
    for (u8 i = 0; i < 88; i++) {
        rows = h->columns;
        h->slots[i].next = 0xFE;
        h->slots[i].width = 0xFE;
        h->slots[i].rows = 0;
        h->slots[i].freeRows = rows;
    }
    h->slots[0].next = 0xFF;
    h->slots[0].width = 88;
    h->slots[0].rows = 0;
    h->first = 0;
    h->columnsLeft = 88;
}
/* There always is one: 88 slots for 88 columns. The original has no return for
 * the other case. */
u8 FindFreeVRAMSlotEntry(Heaps *h) {
    for (u8 i = 0; i < 88; i++) if (h->slots[i].next == 0xFE) return i;
#ifdef TARGET_PC
    return 0;
#endif
}
u8 GetMaxVRAMSlotSize(Heaps *h) {
    u8 widest = 0;
    u8 i = h->first;
    while (i != 0xFF) {
        if (h->slots[i].width > widest) widest = h->slots[i].width;
        i = h->slots[i].next;
    }
    return widest;
}
void StubEmpty(Heaps *h) { s32 unused[3]; }
}
