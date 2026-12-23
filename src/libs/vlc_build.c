#include "common.h"

extern u8 packedCodes[] asm("D_800A434C");

/*
 * Unpacks the table DecDCTvlc2 reads. A byte below 0xF0 is a count, less one,
 * of bytes to follow, or to repeat from `back` bytes ago; 0xF0 ends repeating,
 * and more than that sets how far back. Then each entry of 8 bytes is xored
 * with the one before.
 */
void DecDCTvlcBuild(u16 *table) {
    s32 back = 0;
    u8 *from = packedCodes;
    u8 *to = (u8 *)table;
    s32 count, i;
    u8 code;

    do {
        code = *from++;
        count = code;
        if (code < 0xF0) {
            if (back) {
                for (; count >= 0; count--) {
                    *to = to[-back];
                    to++;
                }
            } else {
                for (; count >= 0; count--) *to++ = *from++;
            }
        } else if (count == 0xF0) {
            back = 0;
        } else {
            back = (count << 8 | *from++) - 0xF0FF;
        }
    } while (back != 0xF00);
    for (i = 4; i <= 0x87FF; i++) table[i] ^= table[i - 4];
}
