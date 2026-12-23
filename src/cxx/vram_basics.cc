/*
 * The start of the two allocators: main memory, handed out in units of 16
 * bytes, and texture memory, handed out in columns.
 */
#include "screen.hh"
static inline void Fill(s32 *start, u32 size, s32 fill) {
    s32 *end = (s32 *)((u8 *)start + size);
    for (s32 *p = start; p != end; p++) *p = fill;
}
extern "C" {

void FreeVRAMSlot(Screen *h, VramRect r) {
    u8 rows = (r.h + 15) / 16;
    Point at;
    at.x = (r.x - h->w) >> 3;
    at.y = (r.y - 256) >> 4;
    FreeAndCoalesceVRAMSlot(h, at, rows);
}
void InitHeapConfig(Screen *h, u8 *start, u32 size) {
    h->start = start;
    if (size >> 4 <= 0xFFFF) h->bytes = size;
    else h->bytes = 0xFFFF0;
}
void func_80014928(Screen *h, s32 fill) {
    s32 *end = (s32 *)((u8 *)h->start + h->bytes);
    for (s32 *p = (s32 *)h->start; p != end; p++) *p = fill;
}
/* Fills what is free. */
void ClearHeapBlocks(Screen *h, s32 fill) {
    u16 i = h->firstRun;
    while (i != 0xFFFF) {
        Fill((s32 *)h->runs[i].at, h->runs[i].units * 16, fill);
        i = h->runs[i].next;
    }
}
void InitVRAMSlotArray(Screen *h) {
    u8 rows;
    for (u8 i = 0; i < 88; i++) {
        rows = h->rows;
        h->slots[i].next = 0xFE;
        h->slots[i].width = 0xFE;
        h->slots[i].rows = 0;
        h->slots[i].freeRows = rows;
    }
    h->slots[0].next = 0xFF;
    h->slots[0].width = 88;
    h->slots[0].rows = 0;
    h->firstSlot = 0;
    h->columnsLeft = 88;
}
/* There always is one: 88 slots for 88 columns. The original has no return for
 * the other case. */
u8 FindFreeVRAMSlotEntry(Screen *h) {
    for (u8 i = 0; i < 88; i++) if (h->slots[i].next == 0xFE) return i;
#ifdef TARGET_PC
    return 0;
#endif
}
u8 GetMaxVRAMSlotSize(Screen *h) {
    u8 widest = 0;
    u8 i = h->firstSlot;
    while (i != 0xFF) {
        if (h->slots[i].width > widest) widest = h->slots[i].width;
        i = h->slots[i].next;
    }
    return widest;
}
void StubEmpty(Screen *h) { s32 unused[3]; }
}
