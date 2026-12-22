/*
 * Handing out palettes. A palette block holds sixteen rows, one bit each.
 */
typedef unsigned char u8; typedef short s16; typedef unsigned short u16; typedef int s32;
struct Point { s16 x, y; };
struct VramRect { s16 x, y, w, h; };
struct PaletteBlock { u8 flags, p01; u16 used; Point at; };   /* flags: 1 = 256 colours, 2 = in use */
struct VramHeap { s16 x, y; u8 p04[0xA29C]; PaletteBlock blocks[12]; u8 p300[4]; u16 big, small; }; /* A304 */
extern "C" {
void FreeAndCoalesceVRAMSlot(VramHeap *heap, Point cell, u8 rows);
}
static inline void SetRect(VramRect *r, s16 x, s16 y, s16 w, s16 h) { r->x = x; r->y = y; r->w = w; r->h = h; }
static inline void FreeSlot(VramHeap *heap, VramRect r) {
    s32 h = r.h + 15;
    if (h < 0) h = r.h + 30;
    u8 rows = (unsigned int)h >> 4;
    Point cell;
    cell.x = (r.x - heap->x) >> 3;
    cell.y = (r.y - 0x100) >> 4;
    FreeAndCoalesceVRAMSlot(heap, cell, rows);
}
extern "C" {
void FreeAndCoalesceVRAMSlot(VramHeap *heap, Point cell, u8 rows);
u8 AllocateVRAMSlot(VramHeap *heap, VramRect *r, u8 depth, s16 w, s16 h);
u8 AllocateCLUTSlot(VramHeap *heap, Point *at, u8 depth) {
    PaletteBlock *b = heap->blocks;
    for (s16 i = 0; i < 12; b++, i++) {
        if ((b->flags & 2) && (b->flags & 1) == depth && b->used < 0xFFFF) {
            u16 bit = 1;
            for (s16 row = 0; row < 16; row++) {
                if (!(bit & b->used)) {
                    b->used |= bit;
                    *at = b->at;
                    at->y += row;
                    if (depth == 1) heap->big++;
                    else heap->small++;
                    return 1;
                }
                bit <<= 1;
            }
        }
    }
    b = heap->blocks;
    for (s16 i = 0; i < 12; b++, i++) {
        if (!(b->flags & 2)) {
            VramRect r;
            if (AllocateVRAMSlot(heap, &r, 2, depth == 1 ? 256 : 16, 16)) {
                b->flags = depth | 2;
                b->used = 1;
                b->at.x = r.x;
                b->at.y = r.y;
                *at = b->at;
                if (depth == 1) heap->big++;
                else heap->small++;
                return 1;
            }
        }
    }
    return 0;
}
/* Give one row back; the block goes with its last row unless it is kept. */
void FreeCLUTSlot(VramHeap *heap, Point *at) {
    PaletteBlock *b = heap->blocks;
    for (s16 i = 0; i < 12; b++, i++) {
        if ((b->flags & 2) && b->at.x == at->x && b->at.y == (s16)(at->y & 0xFFF0)) {
            u16 bit = 1 << (at->y - b->at.y);
            if (b->used & bit) {
                if (b->flags & 1) heap->big--;
                else heap->small--;
            }
            b->used &= ~bit;
            if (b->used == 0 && !(b->flags & 4)) {
                VramRect r;
                SetRect(&r, b->at.x, b->at.y, b->flags & 1 ? 256 : 16, 16);
                FreeSlot(heap, r);
                b->flags = 0;
                return;
            }
        }
    }
}
}
