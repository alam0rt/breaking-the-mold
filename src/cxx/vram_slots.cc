/*
 * Handing out texture memory. VRAM is cut into columns; each column is a chain
 * of slots, and a slot marks which of its sixteen rows are taken.
 */
#include "screen.hh"

/* Takes w columns and h rows. A picture may not cross the edge of the texture
   page it starts in, so some columns can be skipped first. */
u8 Screen::TakeAligned(Point *at, u8 w, u8 h, u8 depth) {
    u8 slot = firstSlot;
    u8 x = 0;
    while (slot != 0xFF) {
        if (slots[slot].width >= w && slots[slot].rows == 0) {
            u8 width = slots[slot].width;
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
                    u8 n = FreeSlot();
                    slots[n].freeRows = rows;
                    slots[n].next = slots[slot].next;
                    slots[n].width = slots[slot].width - skip;
                    slots[n].rows = 0;
                    slots[slot].next = n;
                    slots[slot].width = skip;
                    slot = n;
                    x += skip;
                }
                if (slots[slot].width != w) {
                    u8 n = FreeSlot();
                    slots[n].freeRows = rows;
                    slots[n].next = slots[slot].next;
                    slots[n].width = slots[slot].width - w;
                    slots[n].rows = 0;
                    slots[slot].next = n;
                    slots[slot].width = w;
                }
                u16 mask = 0;
                u16 bit = 1;
                for (u8 i = 0; i < h; i++) {
                    mask |= bit;
                    bit <<= 1;
                }
                slots[slot].rows = mask;
                slots[slot].freeRows = rows - h;
                at->x = x;
                at->y = 0;
                columnsLeft -= slots[slot].width + skip;
                return 1;
            }
        }
        x += slots[slot].width;
        slot = slots[slot].next;
    }
    return 0;
}

/* Looks for a slot of just this width with h rows free, and takes them. */
u8 Screen::TakeColumns(Point *at, u8 w, u8 h) {
    u8 x = 0;
    u8 slot = firstSlot;
    while (slot != 0xFF) {
        if (slots[slot].width == w && slots[slot].freeRows >= h) {
            u16 bit = 1;
            u8 run = 0;
            u8 i;
            u16 rows = slots[slot].rows;
            for (i = 0; i < this->rows; i++) {
                if (bit & rows) run = 0;
                else {
                    run++;
                    if (run == h) break;
                }
                bit <<= 1;
            }
            if (i < this->rows) {
                if (rows == 0) columnsLeft -= slots[slot].width;
                u8 top = i + 1 - h;
                bit = 1 << top;
                for (i = 0; i < h; i++) {
                    rows |= bit;
                    bit <<= 1;
                }
                bit = 1;
                u8 most = 0;
                slots[slot].rows = rows;
                at->x = x;
                at->y = top;
                /* run is not cleared first, so the count can start too high */
                for (i = 0; i < this->rows; i++) {
                    if (bit & rows) run = 0;
                    else {
                        run++;
                        if (run >= most) most = run;
                    }
                    bit <<= 1;
                }
                slots[slot].freeRows = most;
                return 1;
            }
        }
        x += slots[slot].width;
        slot = slots[slot].next;
    }
    return 0;
}

/* Gives rows back, and joins the slot to its neighbours if they are free too. */
void Screen::FreeColumns(Point at, u8 h) {
    u8 before = 0xFF;
    u8 x = 0;
    u8 slot = firstSlot;
    while (slot != 0xFF) {
        if (x == at.x) {
            u16 rows = slots[slot].rows;
            u16 bit = 1 << at.y;
            for (u8 i = 0; i < h; i++) {
                rows ^= bit;
                bit <<= 1;
            }
            bit = 1;
            u8 most = 0;
            u8 run = 0;
            slots[slot].rows = rows;
            for (u8 i = 0; i < this->rows; i++) {
                if (bit & rows) run = 0;
                else {
                    run++;
                    if (run >= most) most = run;
                }
                bit <<= 1;
            }
            slots[slot].freeRows = most;
            if (rows == 0) {
                columnsLeft += slots[slot].width;
                if (before != 0xFF && slots[before].rows == 0) {
                    slots[before].next = slots[slot].next;
                    slots[before].width += slots[slot].width;
                    slots[slot].next = 0xFE;
                    slots[slot].width = 0xFE;
                    slot = before;
                }
                u8 after = slots[slot].next;
                if (after != 0xFF && slots[after].rows == 0) {
                    slots[slot].next = slots[after].next;
                    slots[slot].width += slots[after].width;
                    slots[after].next = 0xFE;
                    slots[after].width = 0xFE;
                }
            }
            return;
        }
        before = slot;
        x += slots[slot].width;
        slot = slots[slot].next;
    }
}
