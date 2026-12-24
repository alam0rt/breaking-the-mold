/* =============================================================================
 * jpeg.c  --  JPEG pictures, for the films of the HD pack
 * =============================================================================
 * Only what tools/hdpack.py writes: baseline, three colours, all at full size.
 * Anything else, or a damaged file, gives 0.
 * ========================================================================== */
#include <math.h>
#include <string.h>

#include "hd_pack.h"

typedef unsigned char U8;

typedef struct Huffman { U8 bits[0x10000], value[0x10000]; int ready; } Huffman;    /* by the next 16 bits */
typedef struct Bits { const U8 *p, *end; unsigned long long have; int count, over; } Bits;

static unsigned peek16(Bits *b) {
    while (b->count < 16) {
        unsigned v = 0;
        if (b->p < b->end && !(b->p[0] == 0xFF && (b->p + 1 >= b->end || b->p[1] != 0))) {
            v = *b->p;
            b->p += v == 0xFF ? 2 : 1;
        } else {
            b->over++;                  /* past the end: zeros */
        }
        b->have = b->have << 8 | v;
        b->count += 8;
    }
    return (unsigned)(b->have >> (b->count - 16)) & 0xFFFF;
}

static int take(Bits *b, int n) {
    unsigned v;
    if (!n) return 0;
    v = peek16(b) >> (16 - n);
    b->count -= n;
    return (int)v;
}

/* A number of n bits, whose first bit is 0 when it is negative. */
static int number(Bits *b, int n) {
    int v = take(b, n);
    return n && v < 1 << (n - 1) ? v - (1 << n) + 1 : v;
}

static int symbol(Bits *b, const Huffman *h) {
    unsigned next = peek16(b);
    if (!h->bits[next]) return -1;
    b->count -= h->bits[next];
    return h->value[next];
}

static int read_huffman(Huffman *h, const U8 *counts, const U8 *values, int total) {
    unsigned code = 0;
    int bits, i, n = 0;
    memset(h->bits, 0, sizeof(h->bits));
    for (bits = 1; bits <= 16; bits++) {
        for (i = 0; i < counts[bits - 1]; i++, n++) {
            unsigned size = 1u << (16 - bits);
            if (n >= total || code + size > 0x10000) return 0;
            memset(h->bits + code, bits, size);
            memset(h->value + code, values[n], size);
            code += size;
        }
    }
    h->ready = 1;
    return 1;
}

static int read_block(Bits *b, const Huffman *dc, const Huffman *ac, const int quant[64], int *last, float out[64]) {
    static const U8 k_zigzag[64] = {
        0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
        35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63 };
    static float wave[8][8];
    float in[64] = { 0 }, half[64];
    int used[8] = { 1 }, k, x, y, u, s;
    if (wave[0][0] == 0) {
        for (x = 0; x < 8; x++) for (u = 0; u < 8; u++)
            wave[x][u] = (float)((u ? 0.5 : sqrt(0.125)) * cos((2 * x + 1) * u * 3.14159265358979323846 / 16));
    }
    s = symbol(b, dc);
    if (s < 0 || s > 11) return 0;
    *last += number(b, s);
    in[0] = (float)(*last * quant[0]);
    for (k = 1; k < 64; k++) {
        int at;
        s = symbol(b, ac);
        if (s < 0) return 0;
        if (s == 0) break;
        k += s >> 4;
        if (s == 0xF0) continue;
        if (k > 63 || !(s & 15)) return 0;
        at = k_zigzag[k];
        in[at] = (float)(number(b, s & 15) * quant[k]);
        used[at / 8] = 1;
    }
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

static U8 clamp(float v) { return (U8)(v < 0 ? 0 : v > 254.5f ? 255 : v + 0.5f); }

int jpeg_picture(const unsigned char *data, unsigned size, int w, int h, unsigned char *rgba) {
    static Huffman tables[2][2];
    static int quant[4][64];
    const U8 *p = data + 2, *end = data + size;
    int which[3] = { 0, 0, 0 }, dc[3], ac[3], last[3] = { 0, 0, 0 }, sized = 0, c, i, x, y, left, top;
    Bits bits;

    memset(quant, 0, sizeof(quant));
    tables[0][0].ready = tables[0][1].ready = tables[1][0].ready = tables[1][1].ready = 0;
    if (size < 4 || data[0] != 0xFF || data[1] != 0xD8) return 0;
    for (;;) {
        const U8 *q, *next;
        int kind;
        if (end - p < 4 || p[0] != 0xFF) return 0;
        kind = p[1];
        q = p + 4;
        next = p + 2 + (p[2] << 8 | p[3]);
        if (next < q || next > end) return 0;
        if (kind == 0xDB) {
            for (; q < next; q += 65) {
                if (next - q < 65 || q[0] > 3) return 0;
                for (i = 0; i < 64; i++) quant[q[0]][i] = q[1 + i];
            }
        } else if (kind == 0xC4) {
            while (q < next) {
                int total = 0;
                if (next - q < 17 || (q[0] & 0xEE)) return 0;
                for (i = 0; i < 16; i++) total += q[1 + i];
                if (next - q < 17 + total || !read_huffman(&tables[q[0] >> 4][q[0] & 15], q + 1, q + 17, total)) return 0;
                q += 17 + total;
            }
        } else if (kind == 0xC0) {
            if (next - q < 15 || q[0] != 8 || (q[1] << 8 | q[2]) != h || (q[3] << 8 | q[4]) != w || q[5] != 3) return 0;
            for (c = 0; c < 3; c++) {
                if (q[7 + c * 3] != 0x11 || q[8 + c * 3] > 3) return 0;
                which[c] = q[8 + c * 3];
            }
            sized = 1;
        } else if (kind == 0xDA) {
            if (!sized || next - q < 10 || q[0] != 3) return 0;
            for (c = 0; c < 3; c++) {
                dc[c] = q[2 + c * 2] >> 4;
                ac[c] = q[2 + c * 2] & 15;
                if (dc[c] > 1 || ac[c] > 1 || !tables[0][dc[c]].ready || !tables[1][ac[c]].ready) return 0;
            }
            p = next;
            break;
        } else if ((kind >= 0xC1 && kind <= 0xCF) || kind == 0xDD || kind < 0xC0) {
            return 0;                   /* another kind of JPEG */
        }
        p = next;
    }
    memset(&bits, 0, sizeof(bits));
    bits.p = p;
    bits.end = end;
    for (top = 0; top < h; top += 8) for (left = 0; left < w; left += 8) {
        float block[3][64];
        for (c = 0; c < 3; c++) {
            if (!read_block(&bits, &tables[0][dc[c]], &tables[1][ac[c]], quant[which[c]], &last[c], block[c])) return 0;
        }
        if (bits.over > 8) return 0;
        for (y = 0; y < 8 && top + y < h; y++) for (x = 0; x < 8 && left + x < w; x++) {
            float light = block[0][y * 8 + x] + 128, blue = block[1][y * 8 + x], red = block[2][y * 8 + x];
            U8 *to = rgba + ((top + y) * w + left + x) * 4;
            to[0] = clamp(light + 1.402f * red);
            to[1] = clamp(light - 0.344136f * blue - 0.714136f * red);
            to[2] = clamp(light + 1.772f * blue);
            to[3] = 255;
        }
    }
    return 1;
}
