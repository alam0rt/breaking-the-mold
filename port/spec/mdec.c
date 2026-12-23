/* =============================================================================
 * mdec.c  --  the PlayStation's compressed pictures (version 2)
 * =============================================================================
 * Used for the frames of the films, the loading pictures and the credits. A
 * picture is a series of 16x16 blocks, down and then across, each with six 8x8
 * tables of waves: red, blue and four of brightness.
 * ========================================================================== */
#include <math.h>
#include <string.h>

#include "disc.h"

typedef unsigned char U8;

typedef struct Code { U8 bits, run, level; } Code;      /* bits: without the sign */

static const Code *code_table(void) {
    /* Codes that begin alike and count up from there: {begin, its bits, bits that count, run and level of each} */
    static const struct { U8 begin, bits, count; U8 codes[16][2]; } k_groups[] = {
        { 3, 2, 0, { {0,1} } }, { 3, 3, 0, { {1,1} } }, { 2, 3, 1, { {0,2}, {2,1} } },
        { 5, 5, 0, { {0,3} } }, { 3, 4, 1, { {4,1}, {3,1} } },
        { 1, 4, 2, { {7,1}, {6,1}, {1,2}, {5,1} } }, { 1, 5, 2, { {2,2}, {9,1}, {0,4}, {8,1} } },
        { 4, 5, 3, { {13,1}, {0,6}, {12,1}, {11,1}, {3,2}, {1,3}, {0,5}, {10,1} } },
        { 1, 7, 3, { {16,1}, {5,2}, {0,7}, {2,3}, {1,4}, {15,1}, {14,1}, {4,2} } },
        { 1, 8, 4, { {0,11}, {8,2}, {4,3}, {0,10}, {2,4}, {7,2}, {21,1}, {20,1},
                     {0,9}, {19,1}, {18,1}, {1,5}, {3,3}, {0,8}, {6,2}, {17,1} } },
        { 1, 9, 4, { {10,2}, {9,2}, {5,3}, {3,4}, {2,5}, {1,7}, {1,6}, {0,15},
                     {0,14}, {0,13}, {0,12}, {26,1}, {25,1}, {24,1}, {23,1}, {22,1} } },
        { 1, 10, 4, { {0,31}, {0,30}, {0,29}, {0,28}, {0,27}, {0,26}, {0,25}, {0,24},
                      {0,23}, {0,22}, {0,21}, {0,20}, {0,19}, {0,18}, {0,17}, {0,16} } },
        { 1, 11, 4, { {0,40}, {0,39}, {0,38}, {0,37}, {0,36}, {0,35}, {0,34}, {0,33},
                      {0,32}, {1,14}, {1,13}, {1,12}, {1,11}, {1,10}, {1,9}, {1,8} } },
        { 1, 12, 4, { {1,18}, {1,17}, {1,16}, {1,15}, {6,3}, {16,2}, {15,2}, {14,2},
                      {13,2}, {12,2}, {11,2}, {31,1}, {30,1}, {29,1}, {28,1}, {27,1} } },
    };
    static Code table[0x10000];                         /* by the next 16 bits */
    size_t g;
    if (table[0xFFFF].bits) return table;
    for (g = 0; g < sizeof(k_groups) / sizeof(k_groups[0]); g++) {
        int bits = k_groups[g].bits + k_groups[g].count, i, j;
        for (i = 0; i < 1 << k_groups[g].count; i++) {
            int first = (k_groups[g].begin << k_groups[g].count | i) << (16 - bits);
            Code code = { (U8)bits, k_groups[g].codes[i][0], k_groups[g].codes[i][1] };
            for (j = 0; j < 1 << (16 - bits); j++) table[first + j] = code;
        }
    }
    return table;
}

/* The bits come highest first in 16-bit words that are stored lowest byte first. */
typedef struct Bits { const U8 *words; unsigned at, end; } Bits;

static unsigned word(const Bits *b, unsigned n) {
    return n * 16 < b->end ? (unsigned)(b->words[n * 2] | b->words[n * 2 + 1] << 8) : 0;
}
static unsigned peek(const Bits *b, int n) {            /* up to 16 */
    unsigned v = word(b, b->at / 16) << 16 | word(b, b->at / 16 + 1);
    return v << b->at % 16 >> (32 - n);
}
static int take(Bits *b, int n) {
    unsigned v = peek(b, n);
    b->at += (unsigned)n;
    return (int)v;
}
static int take_signed10(Bits *b) {
    int v = take(b, 10);
    return v > 511 ? v - 1024 : v;
}

static int decode_block(Bits *b, int scale, float out[64]) {
    static const U8 k_quant[64] = {
        2, 16, 19, 22, 26, 27, 29, 34, 16, 16, 22, 24, 27, 29, 34, 37, 19, 22, 26, 27, 29, 34, 34, 38,
        22, 22, 26, 27, 29, 34, 37, 40, 22, 26, 27, 29, 32, 35, 40, 48, 26, 27, 29, 32, 35, 40, 48, 58,
        26, 27, 29, 34, 38, 46, 56, 69, 27, 29, 35, 38, 46, 56, 69, 83 };
    static const U8 k_zigzag[64] = {
        0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
        35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63 };
    static float wave[8][8];
    const Code *codes = code_table();
    float in[64] = { 0 }, half[64];
    int used[8] = { 0 }, k = 0, x, y, u;                /* used: this row has something */

    if (wave[0][0] == 0) {
        for (x = 0; x < 8; x++) for (u = 0; u < 8; u++)
            wave[x][u] = (float)((u ? 0.5 : sqrt(0.125)) * cos((2 * x + 1) * u * 3.14159265358979323846 / 16));
    }
    in[0] = (float)(take_signed10(b) * 2);
    used[0] = 1;
    while (peek(b, 2) != 2) {
        int run, level, at;
        if (b->at >= b->end) return 0;
        if (peek(b, 6) == 1) {
            b->at += 6;
            run = take(b, 6);
            level = take_signed10(b);
        } else {
            const Code *code = &codes[peek(b, 16)];
            if (!code->bits) return 0;
            b->at += code->bits;
            run = code->run;
            level = take(b, 1) ? -code->level : code->level;
        }
        k += run + 1;
        if (k > 63) return 0;
        at = k_zigzag[k];
        in[at] = (float)(level * k_quant[at] * scale) / 8.0f;
        used[at / 8] = 1;
    }
    b->at += 2;
    for (y = 0; y < 8; y++) if (used[y]) for (x = 0; x < 8; x++) {
        float sum = 0;
        for (u = 0; u < 8; u++) sum += wave[x][u] * in[y * 8 + u];
        half[y * 8 + x] = sum;
    }
    memset(out, 0, 64 * sizeof(*out));
    for (u = 0; u < 8; u++) if (used[u]) for (y = 0; y < 8; y++) for (x = 0; x < 8; x++) {
        out[y * 8 + x] += wave[y][u] * half[u * 8 + x];
    }
    return 1;
}

static U8 clamp(float v) { return (U8)(v < 0 ? 0 : v > 255 ? 255 : v); }

int mdec_picture(const U8 *data, unsigned size, int w, int h, U8 *rgba) {
    Bits bits = { data + 8, 0, (size - 8) * 8 };
    int scale = data[4] | data[5] << 8, left, top, i, x, y;

    if (size < 8 || data[2] != 0x00 || data[3] != 0x38 || data[6] != 2) return 0;
    for (left = 0; left < w; left += 16) {
        for (top = 0; top < h; top += 16) {
            float block[6][64];
            for (i = 0; i < 6; i++) if (!decode_block(&bits, scale, block[i])) return 0;
            for (y = 0; y < 16 && top + y < h; y++) for (x = 0; x < 16 && left + x < w; x++) {
                float light = block[2 + y / 8 * 2 + x / 8][y % 8 * 8 + x % 8] + 128;
                float red = block[0][y / 2 * 8 + x / 2], blue = block[1][y / 2 * 8 + x / 2];
                U8 *q = rgba + ((top + y) * w + left + x) * 4;
                q[0] = clamp(light + 1.402f * red);
                q[1] = clamp(light - 0.3437f * blue - 0.7143f * red);
                q[2] = clamp(light + 1.772f * blue);
                q[3] = 255;
            }
        }
    }
    return 1;
}
