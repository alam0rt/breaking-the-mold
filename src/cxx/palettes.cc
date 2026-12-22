/*
 * Handing out palettes. A palette block holds sixteen rows, one bit each.
 */
typedef unsigned char u8; typedef short s16; typedef unsigned short u16; typedef int s32;
struct Point { s16 x, y; };
struct VramRect { s16 x, y, w, h; };
struct PaletteBlock { u8 flags, p01; u16 used; Point at; };   /* flags: 1 = 256 colours, 2 = in use */
struct VramHeap { u8 p00[0xA2A0]; PaletteBlock blocks[12]; u8 p300[4]; u16 big, small; }; /* A304 */
extern "C" {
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
}
