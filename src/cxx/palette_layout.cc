/*
 * Laying out the palette blocks, and the rest of video memory after them.
 */
#include "screen.hh"
extern "C" {
extern PaletteBlock D_8009AE40[3];
void InitVRAMSlotTable(Screen *heap, u8 upper, u8 lower) {
    u8 n = 0;
    s16 y = 0xF0;
    heap->rowsTotal = (upper + lower) * 32;
    heap->rowsTotalBig = (upper + lower) * 16;
    heap->rowsBig = 0;
    heap->rowsSmall = 0;
    for (u8 i = 0; i < upper; i++) {
        for (u8 j = 0; j < 3; j++) {
            heap->palettes[n] = D_8009AE40[j];
            heap->palettes[n].at.y = y;
            n++;
        }
        y -= 16;
    }
    y = 0x1F0;
    for (u8 i = 0; i < lower; i++) {
        for (u8 j = 0; j < 3; j++) {
            heap->palettes[n] = D_8009AE40[j];
            heap->palettes[n].at.y = y;
            n++;
        }
        y -= 16;
    }
    for (s16 k = n; k < 12; k++) {
        heap->palettes[k].flags = 0;
        heap->palettes[k].used = 0;
    }
    heap->rows = 16 - lower;
    InitVRAMSlotArray(heap);
}
}
