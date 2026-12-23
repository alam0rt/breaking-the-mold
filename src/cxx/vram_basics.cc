/*
 * The start of the two allocators: main memory, handed out in units of 16
 * bytes, and texture memory, handed out in columns.
 */
#include "screen.hh"
static inline void Fill(s32 *start, u32 size, s32 fill) {
    s32 *end = (s32 *)((u8 *)start + size);
    for (s32 *p = start; p != end; p++) *p = fill;
}

void Screen::FreeTexture(VramRect r) {
    u8 rows = (r.h + 15) / 16;
    Point at;
    at.x = (r.x - w) >> 3;
    at.y = (r.y - 256) >> 4;
    FreeColumns(at, rows);
}
void Screen::SetMemory(u8 *start, u32 size) {
    this->start = start;
    if (size >> 4 <= 0xFFFF) bytes = size;
    else bytes = 0xFFFF0;
}
void Screen::FillMemory(s32 fill) {
    s32 *end = (s32 *)((u8 *)start + bytes);
    for (s32 *p = (s32 *)start; p != end; p++) *p = fill;
}
/* Fills what is free. */
void Screen::FillFree(s32 fill) {
    u16 i = firstRun;
    while (i != 0xFFFF) {
        Fill((s32 *)runs[i].at, runs[i].units * 16, fill);
        i = runs[i].next;
    }
}
void Screen::InitSlots() {
    u8 rows;
    for (u8 i = 0; i < 88; i++) {
        rows = this->rows;
        slots[i].next = 0xFE;
        slots[i].width = 0xFE;
        slots[i].rows = 0;
        slots[i].freeRows = rows;
    }
    slots[0].next = 0xFF;
    slots[0].width = 88;
    slots[0].rows = 0;
    firstSlot = 0;
    columnsLeft = 88;
}
/* There always is one: 88 slots for 88 columns. The original has no return for
 * the other case. */
u8 Screen::FreeSlot() {
    for (u8 i = 0; i < 88; i++) if (slots[i].next == 0xFE) return i;
#ifdef TARGET_PC
    return 0;
#endif
}
u8 Screen::WidestSlot() {
    u8 widest = 0;
    u8 i = firstSlot;
    while (i != 0xFF) {
        if (slots[i].width > widest) widest = slots[i].width;
        i = slots[i].next;
    }
    return widest;
}
void Screen::Nothing() { s32 unused[3]; }
