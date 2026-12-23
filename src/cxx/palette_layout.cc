/*
 * Laying out the palette blocks, and the rest of video memory after them.
 */
#include "screen.hh"
extern "C" PaletteBlock paletteBlocks[3] asm("D_8009AE40");
void Screen::SetTexturePages(u8 upper, u8 lower) {
    u8 n = 0;
    s16 y = 0xF0;
    rowsTotal = (upper + lower) * 32;
    rowsTotalBig = (upper + lower) * 16;
    rowsBig = 0;
    rowsSmall = 0;
    for (u8 i = 0; i < upper; i++) {
        for (u8 j = 0; j < 3; j++) {
            palettes[n] = paletteBlocks[j];
            palettes[n].at.y = y;
            n++;
        }
        y -= 16;
    }
    y = 0x1F0;
    for (u8 i = 0; i < lower; i++) {
        for (u8 j = 0; j < 3; j++) {
            palettes[n] = paletteBlocks[j];
            palettes[n].at.y = y;
            n++;
        }
        y -= 16;
    }
    for (s16 k = n; k < 12; k++) {
        palettes[k].flags = 0;
        palettes[k].used = 0;
    }
    rows = 16 - lower;
    InitSlots();
}
