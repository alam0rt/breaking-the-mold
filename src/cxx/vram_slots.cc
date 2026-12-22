/*
 * Handing out texture memory. VRAM is cut into columns; each column is a chain
 * of slots, and a slot marks which of its sixteen rows are taken.
 */
typedef unsigned char u8; typedef short s16; typedef unsigned short u16; typedef int s32;
struct VramSlot { u16 rows; u8 freeRows, next, width; };
struct VramHeap { u8 p00[0xA08C]; VramSlot slots[88]; u8 first, rows, columnsLeft; }; /* A29C .. A29E */
struct SlotPlace { s16 x, y; };
extern "C" {
u8 FindFreeVRAMSlotEntry(VramHeap *heap);

/* Takes w columns and h rows. A picture may not cross the edge of the texture
   page it starts in, so some columns can be skipped first. */
u8 AllocateVRAMSlotAligned(VramHeap *heap, u16 *at, u8 w, u8 h, u8 depth) {
    u8 slot = heap->first;
    u8 x = 0;
    while (slot != 0xFF) {
        if (heap->slots[slot].width >= w && heap->slots[slot].rows == 0) {
            u8 width = heap->slots[slot].width;
            u8 skip = 0;
            u8 part = x & 7;
            u8 page;
            if (depth == 1) page = 16;
            else if (depth == 2) page = 32;
            else page = 8;
            if ((u8)(page - w) < part) {
                skip = 8 - part;
                width -= skip;
            }
            if (width >= w) {
                if (skip) {
                    u8 n = FindFreeVRAMSlotEntry(heap);
                    heap->slots[n].freeRows = heap->rows;
                    heap->slots[n].next = heap->slots[slot].next;
                    heap->slots[n].width = heap->slots[slot].width - skip;
                    heap->slots[n].rows = 0;
                    heap->slots[slot].next = n;
                    heap->slots[slot].width = skip;
                    slot = n;
                    x += skip;
                }
                if (heap->slots[slot].width != w) {
                    u8 n = FindFreeVRAMSlotEntry(heap);
                    heap->slots[n].freeRows = heap->rows;
                    heap->slots[n].next = heap->slots[slot].next;
                    heap->slots[n].width = heap->slots[slot].width - w;
                    heap->slots[n].rows = 0;
                    heap->slots[slot].next = n;
                    heap->slots[slot].width = w;
                }
                u16 mask = 0;
                u16 bit = 1;
                for (u8 i = 0; i < h; i++) {
                    mask |= bit;
                    bit <<= 1;
                }
                heap->slots[slot].rows = mask;
                heap->slots[slot].freeRows = heap->rows - h;
                at[0] = x;
                at[1] = 0;
                heap->columnsLeft -= heap->slots[slot].width + skip;
                return 1;
            }
        }
        x += heap->slots[slot].width;
        slot = heap->slots[slot].next;
    }
    return 0;
}

/* Looks for a slot of just this width with h rows free, and takes them. */
u8 FindVRAMSlotBySize(VramHeap *heap, u16 *at, u8 w, u8 h) {
    u8 x = 0;
    u8 slot = heap->first;
    while (slot != 0xFF) {
        if (heap->slots[slot].width == w && heap->slots[slot].freeRows >= h) {
            u16 bit = 1;
            u8 run = 0;
            u8 i;
            u16 rows = heap->slots[slot].rows;
            for (i = 0; i < heap->rows; i++) {
                if (bit & rows) run = 0;
                else {
                    run++;
                    if (run == h) break;
                }
                bit <<= 1;
            }
            if (i < heap->rows) {
                if (rows == 0) heap->columnsLeft -= heap->slots[slot].width;
                u8 top = i + 1 - h;
                bit = 1 << top;
                for (i = 0; i < h; i++) {
                    rows |= bit;
                    bit <<= 1;
                }
                bit = 1;
                u8 most = 0;
                heap->slots[slot].rows = rows;
                at[0] = x;
                at[1] = top;
                /* run is not cleared first, so the count can start too high */
                for (i = 0; i < heap->rows; i++) {
                    if (bit & rows) run = 0;
                    else {
                        run++;
                        if (run >= most) most = run;
                    }
                    bit <<= 1;
                }
                heap->slots[slot].freeRows = most;
                return 1;
            }
        }
        x += heap->slots[slot].width;
        slot = heap->slots[slot].next;
    }
    return 0;
}

/* Gives rows back, and joins the slot to its neighbours if they are free too. */
void FreeAndCoalesceVRAMSlot(VramHeap *heap, SlotPlace at, u8 h) {
    u8 before = 0xFF;
    u8 x = 0;
    u8 slot = heap->first;
    while (slot != 0xFF) {
        if (x == at.x) {
            u16 rows = heap->slots[slot].rows;
            u16 bit = 1 << at.y;
            for (u8 i = 0; i < h; i++) {
                rows ^= bit;
                bit <<= 1;
            }
            bit = 1;
            u8 most = 0;
            u8 run = 0;
            heap->slots[slot].rows = rows;
            for (u8 i = 0; i < heap->rows; i++) {
                if (bit & rows) run = 0;
                else {
                    run++;
                    if (run >= most) most = run;
                }
                bit <<= 1;
            }
            heap->slots[slot].freeRows = most;
            if (rows == 0) {
                heap->columnsLeft += heap->slots[slot].width;
                if (before != 0xFF && heap->slots[before].rows == 0) {
                    heap->slots[before].next = heap->slots[slot].next;
                    heap->slots[before].width += heap->slots[slot].width;
                    heap->slots[slot].next = 0xFE;
                    heap->slots[slot].width = 0xFE;
                    slot = before;
                }
                u8 after = heap->slots[slot].next;
                if (after != 0xFF && heap->slots[after].rows == 0) {
                    heap->slots[slot].next = heap->slots[after].next;
                    heap->slots[slot].width += heap->slots[after].width;
                    heap->slots[after].next = 0xFE;
                    heap->slots[after].width = 0xFE;
                }
            }
            return;
        }
        before = slot;
        x += heap->slots[slot].width;
        slot = heap->slots[slot].next;
    }
}
}
