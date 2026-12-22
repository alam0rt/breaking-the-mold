/*
 * Laying out the palette blocks, and the rest of video memory after them.
 */
typedef unsigned char u8; typedef short s16; typedef unsigned short u16; typedef int s32;
struct Point { s16 x, y; };
struct PaletteBlock { u8 flags, p01; u16 used; Point at; };
struct VramHeap { u8 p00[0xA29D], rowsFree, pA29E[2]; PaletteBlock blocks[12]; u16 total, totalBig, big, small; };
extern "C" {
extern PaletteBlock D_8009AE40[3];
void InitVRAMSlotArray(VramHeap *heap);
void InitVRAMSlotTable(VramHeap *heap, u8 upper, u8 lower) {
    u8 n = 0;
    s16 y = 0xF0;
    heap->total = (upper + lower) * 32;
    heap->totalBig = (upper + lower) * 16;
    heap->big = 0;
    heap->small = 0;
    for (u8 i = 0; i < upper; i++) {
        for (u8 j = 0; j < 3; j++) {
            heap->blocks[n] = D_8009AE40[j];
            heap->blocks[n].at.y = y;
            n++;
        }
        y -= 16;
    }
    y = 0x1F0;
    for (u8 i = 0; i < lower; i++) {
        for (u8 j = 0; j < 3; j++) {
            heap->blocks[n] = D_8009AE40[j];
            heap->blocks[n].at.y = y;
            n++;
        }
        y -= 16;
    }
    for (s16 k = n; k < 12; k++) {
        heap->blocks[k].flags = 0;
        heap->blocks[k].used = 0;
    }
    heap->rowsFree = 16 - lower;
    InitVRAMSlotArray(heap);
}
}
