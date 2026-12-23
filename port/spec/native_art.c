/* =============================================================================
 * native_art.c  --  pictures and lettering for the load page
 * =============================================================================
 * The game has no art for saving and loading, so this puts some together from
 * its own: letters cut out of the menu's pages, and the loading pictures made
 * smaller. It is all read from the player's disc when it is needed. The result
 * is ordinary sprites, which the game finds by number like any other, so its
 * own code moves, tints and draws them.
 *
 * The formats are those of tools/blb_project.py and docs/blb.
 * ========================================================================== */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "port_runtime.h"
#include "port_saves.h"

typedef unsigned char  U8;
typedef unsigned short U16;
typedef unsigned int   U32;

extern int CdBLB_ReadSectors(U16 sector, U16 count, U8 *to);

static U16 get16(const U8 *p) { return (U16)(p[0] | p[1] << 8); }
static U32 get32(const U8 *p) { return get16(p) | (U32)get16(p + 2) << 16; }
static void put16(U8 *p, unsigned v) { p[0] = (U8)v; p[1] = (U8)(v >> 8); }
static void put32(U8 *p, U32 v) { put16(p, v); put16(p + 2, v >> 16); }

/* ---- reading the disc ----------------------------------------------------- */

/* The parts of the header that are used here (src/cxx/level_data.hh). */
enum {
    LEVEL_BYTES = 0x70, LEVEL_COUNT = 26, LEVEL_INDEX = 0x0C, LEVEL_STAGE_SIZE = 0x10,
    LEVEL_TILE_SECTOR = 0x1E, LEVEL_TILE_SECTORS = 0x2C, LEVEL_MAP_SECTOR = 0x3A, LEVEL_MAP_SECTORS = 0x48,
    HEADER_SCREENS = 0xCCC, HEADER_RESULTS = 0xECC, HEADER_STEPS = 0xF30, HEADER_KINDS = 0xF36, HEADER_ARGS = 0xF92,
    STEP_IS_LEVEL = 3, STEP_IS_SCREEN = 4
};
enum { ASSET_HEADER = 100, ASSET_MAPS = 200, ASSET_LAYERS = 201, ASSET_PIXELS = 300, ASSET_TILE_PALETTES = 301,
       ASSET_PALETTES = 400, ASSET_SPRITES = 600 };

static U8 *read_sectors(unsigned sector, unsigned count) {
    U8 *block = malloc(count * 2048 + 1);
    if (block && CdBLB_ReadSectors((U16)sector, (U16)count, block)) return block;
    free(block);
    return NULL;
}

static const U8 *disc_header(void) {
    static U8 *header;
    if (!header) header = read_sectors(0, 2);
    return header;
}

/* One item of a {count, {number, size, offset} ...} list. */
static const U8 *find_item(const U8 *list, U32 number) {
    U32 i, n = get32(list);
    for (i = 0; i < n && i < 5000; i++) {
        if (get32(list + 4 + 12 * i) == number) return list + get32(list + 12 + 12 * i);
    }
    return NULL;
}
static const U8 *nth_item(const U8 *list, U32 n) { return list + get32(list + 12 + 12 * n); }

/* ---- pictures in memory --------------------------------------------------- */

typedef struct Image { int w, h; U8 *px; } Image;       /* RGBA */
typedef struct Box { int l, t, r, b; } Box;

static Image new_image(int w, int h) {
    Image image = { w, h, calloc((size_t)w * h, 4) };
    if (!image.px) image.w = image.h = 0;
    return image;
}
static void drop_image(Image *image) {
    free(image->px);
    memset(image, 0, sizeof(*image));
}
static U8 *at(const Image *image, int x, int y) { return image->px + (y * image->w + x) * 4; }
static int inside(const Image *image, int x, int y) { return x >= 0 && y >= 0 && x < image->w && y < image->h; }

/* Puts a part of one picture on another, scaled. Every pixel is the mean of
 * what it covers. */
static void paste(Image *to, int left, int top, const Image *from, Box box, double sx, double sy) {
    int w = (int)((box.r - box.l) * sx + 0.5), h = (int)((box.b - box.t) * sy + 0.5), x, y, c;
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            double x0 = box.l + x / sx, x1 = box.l + (x + 1) / sx, y0 = box.t + y / sy, y1 = box.t + (y + 1) / sy;
            double sum[4] = { 0, 0, 0, 0 }, whole = 0;
            int ix, iy;
            if (!inside(to, left + x, top + y)) continue;
            for (iy = (int)y0; iy < y1; iy++) {
                for (ix = (int)x0; ix < x1; ix++) {
                    double part = (fmin(ix + 1, x1) - fmax(ix, x0)) * (fmin(iy + 1, y1) - fmax(iy, y0));
                    const U8 *p;
                    whole += part;
                    if (!inside(from, ix, iy)) continue;
                    p = at(from, ix, iy);
                    if (!p[3]) continue;
                    for (c = 0; c < 3; c++) sum[c] += p[c] * part;
                    sum[3] += part;
                }
            }
            if (sum[3] * 2 > whole) {
                U8 *q = at(to, left + x, top + y);
                for (c = 0; c < 3; c++) q[c] = (U8)(sum[c] / sum[3] + 0.5);
                q[3] = 255;
            }
        }
    }
}

/* ---- the menu's layers ---------------------------------------------------- */

/* Draws one layer of tiles. The tiles and the map are in two blocks, or for a
 * results screen both in one. */
static Image draw_layer(const U8 *tiles, const U8 *maps, int layer) {
    const U8 *header = find_item(maps, ASSET_HEADER), *layers = find_item(maps, ASSET_LAYERS);
    const U8 *grids = find_item(maps, ASSET_MAPS), *pixels = find_item(tiles, ASSET_PIXELS);
    const U8 *which = find_item(tiles, ASSET_TILE_PALETTES), *palettes = find_item(tiles, ASSET_PALETTES);
    Image image = { 0, 0, NULL };
    const U8 *grid;
    int cols, rows, full, i, x, y;

    if (!header || !layers || !grids || !pixels || !which || !palettes) return image;
    cols = get16(layers + layer * 92 + 4);
    rows = get16(layers + layer * 92 + 6);
    grid = nth_item(grids, layer);
    full = get16(header + 16);                  /* these have 8 bits a pixel, the others 4 */
    image = new_image(cols * 16, rows * 16);
    if (!image.px) return image;
    for (i = 0; i < cols * rows; i++) {
        int tile = (get16(grid + i * 2) & 0x7FF) - 1;
        const U8 *palette;
        if (tile < 0) continue;
        palette = nth_item(palettes, which[tile]);
        for (y = 0; y < 16; y++) {
            for (x = 0; x < 16; x++) {
                int colour;
                U8 *q = at(&image, i % cols * 16 + x, i / cols * 16 + y);
                if (tile < full) colour = pixels[tile * 256 + y * 16 + x];
                else colour = pixels[full * 256 + (tile - full) * 128 + y * 8 + x / 2] >> (x & 1) * 4 & 15;
                colour = get16(palette + colour * 2);
                if (!colour) continue;
                q[0] = (U8)((colour & 31) * 255 / 31);
                q[1] = (U8)((colour >> 5 & 31) * 255 / 31);
                q[2] = (U8)((colour >> 10 & 31) * 255 / 31);
                q[3] = 255;
            }
        }
    }
    return image;
}

/* A layer of one of the menu's stages, kept while a sprite is being made. */
enum { MENU_STAGES = 6, MENU_LAYERS = 5 };
static Image s_layers[MENU_STAGES + 1][MENU_LAYERS];

static const Image *menu_layer(int stage, int layer) {
    Image *image = &s_layers[stage][layer];
    const U8 *level = disc_header();            /* the menu is the first level */
    if (!image->px && level) {
        const int i = (stage - 1) * 2;
        U8 *tiles = read_sectors(get16(level + LEVEL_TILE_SECTOR + i), get16(level + LEVEL_TILE_SECTORS + i));
        U8 *maps = read_sectors(get16(level + LEVEL_MAP_SECTOR + i), get16(level + LEVEL_MAP_SECTORS + i));
        if (tiles && maps) *image = draw_layer(tiles, maps, layer);
        free(tiles);
        free(maps);
    }
    return image;
}
static void drop_layers(void) {
    int i, j;
    for (i = 0; i <= MENU_STAGES; i++) for (j = 0; j < MENU_LAYERS; j++) drop_image(&s_layers[i][j]);
}

/* ---- the 320x256 pictures: a PlayStation MDEC still, version 2 ------------- */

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

typedef struct Bits { const U8 *words; int at, end; } Bits;

static unsigned peek(const Bits *b, int n) {
    unsigned v = 0;
    int i;
    for (i = b->at; i < b->at + n; i++) v = v << 1 | (i < b->end ? get16(b->words + i / 16 * 2) >> (15 - i % 16) & 1 : 0);
    return v;
}
static int take(Bits *b, int n) {
    unsigned v = peek(b, n);
    b->at += n;
    return (int)v;
}
static int take_signed10(Bits *b) {
    int v = take(b, 10);
    return v > 511 ? v - 1024 : v;
}

/* One 8x8 block of brightness or colour. */
static int decode_block(Bits *b, int scale, double out[64]) {
    static const U8 k_quant[64] = {
        2, 16, 19, 22, 26, 27, 29, 34, 16, 16, 22, 24, 27, 29, 34, 37, 19, 22, 26, 27, 29, 34, 34, 38,
        22, 22, 26, 27, 29, 34, 37, 40, 22, 26, 27, 29, 32, 35, 40, 48, 26, 27, 29, 32, 35, 40, 48, 58,
        26, 27, 29, 34, 38, 46, 56, 69, 27, 29, 35, 38, 46, 56, 69, 83 };
    static const U8 k_zigzag[64] = {
        0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
        35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63 };
    static double wave[8][8];
    const Code *codes = code_table();
    double in[64] = { 0 }, half[64];
    int k = 0, x, y, u;

    if (wave[0][0] == 0) {
        for (x = 0; x < 8; x++) for (u = 0; u < 8; u++)
            wave[x][u] = (u ? 0.5 : sqrt(0.125)) * cos((2 * x + 1) * u * 3.14159265358979323846 / 16);
    }
    in[0] = take_signed10(b) * 2;
    while (peek(b, 2) != 2) {
        int run, level;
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
        in[k_zigzag[k]] = level * k_quant[k_zigzag[k]] * scale / 8.0;
    }
    b->at += 2;
    for (y = 0; y < 8; y++) for (x = 0; x < 8; x++) {
        half[y * 8 + x] = 0;
        for (u = 0; u < 8; u++) half[y * 8 + x] += wave[x][u] * in[y * 8 + u];
    }
    for (y = 0; y < 8; y++) for (x = 0; x < 8; x++) {
        out[y * 8 + x] = 0;
        for (u = 0; u < 8; u++) out[y * 8 + x] += wave[y][u] * half[u * 8 + x];
    }
    return 1;
}

static U8 clamp(double v) { return (U8)(v < 0 ? 0 : v > 255 ? 255 : v); }

/* One of the header's pictures: a loading screen, or Game Over. */
static Image read_picture(int screen) {
    const U8 *header = disc_header(), *entry;
    Image image = { 0, 0, NULL };
    U8 *data;
    Bits bits;
    int left, top, i, x, y;

    if (!header) return image;
    entry = header + HEADER_SCREENS + screen * 16;
    data = read_sectors(get16(entry), get16(entry + 2));
    if (data && get16(data + 2) == 0x3800 && get16(data + 6) == 2) image = new_image(320, 256);
    bits.words = data + 8;
    bits.at = 0;
    bits.end = (get16(entry + 2) * 2048 - 8) * 8;
    for (left = 0; left < image.w; left += 16) {
        for (top = 0; top < image.h; top += 16) {
            double block[6][64];                /* red, blue, four of brightness */
            for (i = 0; i < 6; i++) {
                if (!decode_block(&bits, get16(data + 4), block[i])) {
                    port_log("art: cannot read picture %d", screen);
                    drop_image(&image);
                    free(data);
                    return image;
                }
            }
            for (y = 0; y < 16; y++) for (x = 0; x < 16; x++) {
                double light = block[2 + y / 8 * 2 + x / 8][y % 8 * 8 + x % 8] + 128;
                double red = block[0][y / 2 * 8 + x / 2], blue = block[1][y / 2 * 8 + x / 2];
                U8 *q = at(&image, left + x, top + y);
                q[0] = clamp(light + 1.402 * red);
                q[1] = clamp(light - 0.3437 * blue - 0.7143 * red);
                q[2] = clamp(light + 1.772 * blue);
                q[3] = 255;
            }
        }
    }
    free(data);
    return image;
}

/* ---- making sprites ------------------------------------------------------- */

enum { TABLE_SIZE = PORT_SPR_WORLD - PORT_SPR_LOAD_GAME + LEVEL_COUNT };

/* What LookupSpriteById takes: a count at 12, then the numbers, then five words
 * for each, of which the third is where the sprite is. */
static struct { U32 unused[3], count, ids[TABLE_SIZE], items[TABLE_SIZE][5]; } s_table;

void *port_art_table(void) {
    s_table.count = TABLE_SIZE;                 /* number 0 is never looked for */
    return port_saves_on() ? &s_table : NULL;
}

static void add_sprite(U32 id, U8 *file) {
    int i = (int)(id - PORT_SPR_LOAD_GAME);
    s_table.items[i][2] = (U32)((U8 *)file - (U8 *)&s_table);
    s_table.ids[i] = id;
}

typedef struct Colour { U8 c[3]; U32 count; } Colour;
static int s_sort_by;
static int compare_colours(const void *a, const void *b) {
    const Colour *p = a, *q = b;
    int d = p->c[s_sort_by] - q->c[s_sort_by];
    return d ? d : memcmp(p->c, q->c, 3);
}

/* Chooses 255 colours by halving the most varied group again and again, and
 * fills in the number of each pixel. Colour 0 is left out: it is clear. */
static void choose_colours(const Image *image, U8 *numbers, U16 *palette) {
    static U32 seen[0x8000];
    static U8 number[0x8000];
    Colour *colours = malloc(sizeof(Colour) * 0x8000);
    struct { int first, count; } groups[255];
    int n = 0, used = 1, i, j, c;

    if (!colours) return;
    memset(seen, 0, sizeof(seen));
    for (i = 0; i < image->w * image->h; i++) {
        const U8 *p = image->px + i * 4;
        if (p[3]) seen[p[0] >> 3 | p[1] >> 3 << 5 | p[2] >> 3 << 10]++;
    }
    for (i = 0; i < 0x8000; i++) {
        if (seen[i]) colours[n++] = (Colour){ { (U8)(i & 31), (U8)(i >> 5 & 31), (U8)(i >> 10) }, seen[i] };
    }
    groups[0].first = 0;
    groups[0].count = n;
    while (used < 255) {
        int best = -1, axis = 0;
        U32 worst = 0, sum = 0, half = 0;
        for (i = 0; i < used; i++) {
            U32 pixels = 0;
            for (j = 0; j < groups[i].count; j++) pixels += colours[groups[i].first + j].count;
            for (c = 0; c < 3; c++) {
                int low = 31, high = 0;
                U32 bad;
                for (j = 0; j < groups[i].count; j++) {
                    int v = colours[groups[i].first + j].c[c];
                    if (v < low) low = v;
                    if (v > high) high = v;
                }
                if (high <= low) continue;
                bad = (U32)((high - low) * (high - low)) * (U32)sqrt(pixels + 1.0);
                if (bad > worst) { worst = bad; best = i; axis = c; sum = pixels; }
            }
        }
        if (best < 0) break;                    /* every colour has its own number */
        s_sort_by = axis;
        qsort(colours + groups[best].first, groups[best].count, sizeof(Colour), compare_colours);
        for (j = 0; j < groups[best].count - 1; j++) {
            half += colours[groups[best].first + j].count;
            if (half * 2 >= sum) { j++; break; }
        }
        if (j > groups[best].count - 1) j = groups[best].count - 1;
        groups[used].first = groups[best].first + j;
        groups[used].count = groups[best].count - j;
        groups[best].count = j;
        used++;
    }
    for (i = 0; i < used; i++) {
        U32 sum[3] = { 0, 0, 0 }, pixels = 0;
        for (j = 0; j < groups[i].count; j++) {
            const Colour *p = &colours[groups[i].first + j];
            for (c = 0; c < 3; c++) sum[c] += p->c[c] * p->count;
            pixels += p->count;
            number[p->c[0] | p->c[1] << 5 | p->c[2] << 10] = (U8)(i + 1);
        }
        if (!pixels) continue;
        for (c = 0; c < 3; c++) sum[c] = (sum[c] + pixels / 2) / pixels;
        palette[i + 1] = (U16)(sum[0] | sum[1] << 5 | sum[2] << 10);
        if (!palette[i + 1]) palette[i + 1] = 1;        /* 0 would be clear */
    }
    for (i = 0; i < image->w * image->h; i++) {
        const U8 *p = image->px + i * 4;
        numbers[i] = p[3] ? number[p[0] >> 3 | p[1] >> 3 << 5 | p[2] >> 3 << 10] : 0;
    }
    free(colours);
}

/* Packs one picture into a sprite file: a header of 12 bytes, one animation
 * (12), one frame (36), the runs, the pixels and the palette. Lettering in ink
 * is to be taken away from what is behind it: bit 15 of a colour says so. */
static int make_sprite(U32 id, const Image *image, int ink) {
    int w = image->w, h = image->h, runs = 0, solid = 0, x, y, n;
    U16 palette[256] = { 0 };
    U8 *numbers = calloc((size_t)w * h + 1, 1), *file = calloc((size_t)w * h * 3 + 2 * h + 1024, 1), *p;
    const U8 *row;
    U8 *pixels = calloc((size_t)w * h + 1, 1);

    if (!image->px || !numbers || !file || !pixels) {
        free(numbers);
        free(file);
        free(pixels);
        return 0;
    }
    if (ink) {
        for (n = 1; n < 32; n++) palette[n] = (U16)(0x8000 | n | n << 5 | n << 10);
        for (n = 0; n < w * h; n++) numbers[n] = image->px[n * 4 + 3] ? image->px[n * 4] >> 3 : 0;
    } else {
        choose_colours(image, numbers, palette);
    }
    put16(file, 1);
    put16(file + 2, 24);
    put32(file + 4, 60);
    put32(file + 12, id);
    put16(file + 16, 1);
    put16(file + 20, ink);                      /* drawn see-through */
    put16(file + 24 + 4, 1);                    /* the frame stays for one tick */
    put16(file + 24 + 10, w);
    put16(file + 24 + 12, h);
    p = file + 62;
    for (y = 0; y < h; y++) {
        int end = w;
        unsigned line = y ? 0x8000 : 0;
        row = numbers + y * w;
        while (end && !row[end - 1]) end--;
        x = 0;
        do {
            int skip = 0, copy = 0;
            while (x + skip < end && skip < 127 && !row[x + skip]) skip++;
            x += skip;
            while (x + copy < end && copy < 255 && row[x + copy]) copy++;
            put16(p, line | skip << 8 | copy);
            p += 2;
            runs++;
            memcpy(pixels + solid, row + x, copy);
            solid += copy;
            x += copy;
            line = 0;
        } while (x < end);
    }
    put16(file + 60, runs);
    memcpy(p, pixels, solid);
    p += (solid + 3) & ~3;
    if ((p - file) & 2) p += 2;
    put32(file + 8, (U32)(p - file));
    for (n = 0; n < 256; n++) put16(p + n * 2, palette[n]);
    free(numbers);
    free(pixels);
    add_sprite(id, file);
    return 1;
}

/* ---- pen lettering -------------------------------------------------------- */

/* A letter: where it is, and how far it is moved down. Stage 0 is the screen
 * after a world. box.r = 0 is only a space. */
typedef struct Letter { int stage, layer; Box box; int down; } Letter;
#define SPACE(n) { 0, 0, { (n), 0, 0, 0 }, 0 }

static Image results_layer(void) {
    const U8 *header = disc_header();
    U8 *block = header ? read_sectors(get16(header + HEADER_RESULTS), get16(header + HEADER_RESULTS + 2)) : NULL;
    Image image = { 0, 0, NULL };
    if (block) image = draw_layer(block, block, 4);
    free(block);
    return image;
}

static int make_label(U32 id, const Letter *letters, int count, int gap) {
    Image all = new_image(160, 32), ink, results = { 0, 0, NULL };
    int right = 0, bottom = 0, i, x, y, ok;
    for (i = 0; i < count; i++) {
        const Letter *l = &letters[i];
        const Image *from;
        if (!l->box.r) {
            right += l->box.l;
            continue;
        }
        if (!l->stage && !results.px) results = results_layer();
        from = l->stage ? menu_layer(l->stage, l->layer) : &results;
        for (y = l->box.t; y < l->box.b; y++) {
            for (x = l->box.l; x < l->box.r; x++) {
                int tx = right + x - l->box.l, ty = l->down + y - l->box.t;
                if (!inside(from, x, y) || !inside(&all, tx, ty) || !at(from, x, y)[3]) continue;
                if (at(from, x, y)[0] >= 8 && at(from, x, y)[0] > at(&all, tx, ty)[0]) {
                    memset(at(&all, tx, ty), at(from, x, y)[0], 3);
                    at(&all, tx, ty)[3] = 255;
                    if (ty >= bottom) bottom = ty + 1;
                }
            }
        }
        right += l->box.r - l->box.l + gap;
    }
    ink = new_image(right, bottom);
    for (y = 0; y < ink.h; y++) memcpy(at(&ink, 0, y), at(&all, 0, y), (size_t)ink.w * 4);
    ok = bottom && make_sprite(id, &ink, 1);
    drop_image(&all);
    drop_image(&ink);
    drop_image(&results);
    return ok;
}
#define LABEL(id, letters, gap) make_label(id, letters, sizeof(letters) / sizeof(letters[0]), gap)

#define PEN_LOAD { 1, 4, { 51, 102, 60, 115 }, 1 }, { 1, 4, { 12, 101, 19, 115 }, 0 }, \
                 { 1, 4, { 10, 158, 16, 172 }, 0 }, { 1, 4, { 59, 162, 71, 174 }, 1 }
static const Letter k_load[] = { PEN_LOAD };
static const Letter k_load_game[] = { PEN_LOAD, SPACE(3), { 1, 4, { 47, 75, 83, 90 }, 0 } };
static const Letter k_erase[] = {
    { 1, 4, { 73, 75, 83, 88 }, 1 }, { 1, 4, { 47, 162, 58, 173 }, 2 }, { 1, 4, { 10, 158, 16, 172 }, 0 },
    { 1, 4, { 11, 75, 20, 88 }, 1 }, { 3, 2, { 179, 112, 187, 127 }, 0 } };
static const Letter k_password[] = { { 1, 4, { 1, 155, 72, 175 }, 0 } };
static const Letter k_saved[] = {
    { 0, 0, { 81, 38, 88, 51 }, 0 }, { 0, 0, { 124, 119, 132, 130 }, 0 }, { 0, 0, { 41, 78, 49, 90 }, 0 },
    { 0, 0, { 49, 78, 55, 90 }, 0 }, SPACE(1), { 0, 0, { 109, 58, 117, 70 }, 0 } };

/* ---- the clay title ------------------------------------------------------- */

/* GAME is pressed into the clay of the Game Over picture. This finds the dark
 * red letters, and takes a little of the clay round them along. */
static Image cut_game(void) {
    static const Box k_where[] = { { 84, 22, 127, 98 }, { 127, 47, 217, 100 }, { 150, 100, 163, 119 } };
    enum { OVER = 30, ROUND = 3, WIRE_BOTTOM = 48, WIRE_LEFT = 90, WIRE_RIGHT = 122 };
    Image picture = read_picture(OVER);
    U8 *keep;
    int i, x, y, dx, dy;
    if (!picture.px) return picture;
    keep = calloc((size_t)picture.w * picture.h, 1);
    if (!keep) return picture;
    for (i = 0; i < 3; i++) {
        for (y = k_where[i].t; y < k_where[i].b; y++) {
            for (x = k_where[i].l; x < k_where[i].r; x++) {
                const U8 *p = at(&picture, x, y);
                if (p[0] >= 170 || p[1] * 100 >= p[0] * 58) continue;
                for (dy = -ROUND; dy <= ROUND; dy++) for (dx = -ROUND; dx <= ROUND; dx++) {
                    /* Not the wires that hang behind the G. */
                    if (y + dy < WIRE_BOTTOM && (x + dx < WIRE_LEFT || x + dx > WIRE_RIGHT) && x < 127) continue;
                    if (y < WIRE_BOTTOM && x < 127 && dx * dx + dy * dy > 1) continue;
                    if (dx * dx + dy * dy <= ROUND * ROUND + 1) keep[(y + dy) * picture.w + x + dx] = 1;
                }
            }
        }
    }
    for (i = 0; i < picture.w * picture.h; i++) if (!keep[i]) picture.px[i * 4 + 3] = 0;
    free(keep);
    return picture;
}

static int make_title(void) {
    /* From right to left: each letter lies over the edge of the next. */
    static const struct { int stage, layer; Box box; double sx, sy; int x, y; } k_letters[] = {
        { 2, 2, { 222, 15, 272, 61 }, 0.78, 1.0, 66, 13 },      /* passworD */
        { 2, 2, { 80, 4, 107, 63 }, 0.95, 0.86, 42, 9 },        /* pAssword */
        { 3, 3, { 30, 8, 51, 57 }, 1.15, 0.98, 21, 11 },        /* cOntrols */
        { 3, 3, { 129, 14, 149, 54 }, 1.1, 1.12, 2, 14 },       /* controLs */
    };
    Image title = new_image(224, 80), game = cut_game();
    int i, ok;
    for (i = 0; i < 4; i++) {
        paste(&title, k_letters[i].x, k_letters[i].y, menu_layer(k_letters[i].stage, k_letters[i].layer),
              k_letters[i].box, k_letters[i].sx, k_letters[i].sy);
    }
    paste(&title, 110, 2, &game, (Box){ 78, 14, 224, 126 }, 0.74, 0.68);
    ok = game.px && make_sprite(PORT_SPR_LOAD_GAME_TITLE, &title, 0);
    drop_image(&title);
    drop_image(&game);
    return ok;
}

/* ---- from sprites on the disc --------------------------------------------- */

/* A sprite of one block, copied and given another number. */
static U8 *copy_sprite(unsigned sector, unsigned sectors, U32 id, U32 new_id) {
    U8 *block = read_sectors(sector, sectors), *copy = NULL;
    const U8 *list = block ? find_item(block, ASSET_SPRITES) : NULL;
    U32 i;
    for (i = 0; list && i < get32(list); i++) {
        const U8 *item = list + 4 + 12 * i;
        if (get32(item) != id) continue;
        copy = malloc(get32(item + 4));
        if (copy) memcpy(copy, list + get32(item + 8), get32(item + 4));
        for (i = 0; copy && i < get16(copy); i++) if (get32(copy + 12 + 12 * i) == id) put32(copy + 12 + 12 * i, new_id);
        break;
    }
    free(block);
    return copy;
}

static int make_digits(void) {
    enum { RESULT_DIGITS = (int)0xE4AC9451 };
    const U8 *header = disc_header();
    U8 *file = copy_sprite(get16(header + HEADER_RESULTS), get16(header + HEADER_RESULTS + 2), RESULT_DIGITS, PORT_SPR_DIGITS);
    if (!file) return 0;
    add_sprite(PORT_SPR_DIGITS, file);
    return 1;
}

/* "NOT USED" is on the controls page, for a button that does nothing. */
static int make_not_used(void) {
    enum { LAYOUT_PICTURE = (int)0x81100030, STAGE = 3 };
    static const Box k_where = { 61, 22, 86, 48 };
    const U8 *level = disc_header(), *frame, *runs, *pixels, *palette;
    const int i = (STAGE - 1) * 2;
    U8 *file = copy_sprite(get16(level + LEVEL_MAP_SECTOR + i), get16(level + LEVEL_MAP_SECTORS + i), LAYOUT_PICTURE, 0);
    Image all, sign;
    int x = 0, y = 0, n, ok;
    if (!file) return 0;
    frame = file + get16(file + 2);
    all = new_image(get16(frame + 10), get16(frame + 12));
    sign = new_image(k_where.r - k_where.l, k_where.b - k_where.t);
    runs = file + get32(file + 4) + get32(frame + 32);
    pixels = runs + 2 + 2 * get16(runs);
    palette = file + get32(file + 8);
    for (n = 0; n < get16(runs); n++) {
        unsigned run = get16(runs + 2 + 2 * n), k;
        if (run & 0x8000) { x = 0; y++; }
        x += run >> 8 & 127;
        for (k = 0; k < (run & 255); k++, x++, pixels++) {
            int light = get16(palette + *pixels * 2) & 31;
            if (!inside(&all, x, y) || !*pixels || !light) continue;
            memset(at(&all, x, y), light << 3, 3);
            at(&all, x, y)[3] = 255;
        }
    }
    paste(&sign, 0, 0, &all, k_where, 1, 1);
    ok = make_sprite(PORT_SPR_NOT_USED, &sign, 1);
    drop_image(&all);
    drop_image(&sign);
    free(file);
    return ok;
}

/* The picture shown while a level loads. It has the name of the world on it. */
static int make_world(int level) {
    const U8 *header = disc_header();
    int step, ok = 0;
    for (step = 1; step < header[HEADER_STEPS]; step++) {
        const U8 *entry = header + header[HEADER_ARGS + step] * LEVEL_BYTES;
        if (header[HEADER_KINDS + step] != STEP_IS_LEVEL || entry[LEVEL_INDEX] != level) continue;
        if (header[HEADER_KINDS + step - 1] == STEP_IS_SCREEN) {
            Image picture = read_picture(header[HEADER_ARGS + step - 1]), small = new_image(96, 77);
            paste(&small, 0, 0, &picture, (Box){ 0, 0, 320, 256 }, 96 / 320.0, 77 / 256.0);
            ok = picture.px && make_sprite((U32)PORT_SPR_WORLD + level, &small, 0);
            drop_image(&picture);
            drop_image(&small);
        }
        break;
    }
    return ok;
}

int port_art_make(unsigned int id) {
    int ok = 0;
    if (id < PORT_SPR_LOAD_GAME || id >= PORT_SPR_LOAD_GAME + TABLE_SIZE || !disc_header()) return 0;
    if (s_table.ids[id - PORT_SPR_LOAD_GAME]) return 1;
    switch (id) {
    case PORT_SPR_LOAD_GAME: ok = LABEL(id, k_load_game, 0); break;
    case PORT_SPR_LOAD_GAME_TITLE: ok = make_title(); break;
    case PORT_SPR_LOAD: ok = LABEL(id, k_load, 1); break;
    case PORT_SPR_ERASE: ok = LABEL(id, k_erase, 1); break;
    case PORT_SPR_PASSWORD: ok = LABEL(id, k_password, 0); break;
    case PORT_SPR_SAVED: ok = LABEL(id, k_saved, 0); break;
    case PORT_SPR_NOT_USED: ok = make_not_used(); break;
    case PORT_SPR_DIGITS: ok = make_digits(); break;
    default: ok = make_world((int)(id - PORT_SPR_WORLD)); break;
    }
    drop_layers();
    if (!ok) port_log("art: cannot make sprite %08x", id);
    return ok;
}

/* ---- the page's background ------------------------------------------------ */

enum { SOUND_PAGE = 4, LOAD_PAGE_SECTOR = 0xFF00 };     /* a sector that no disc has */
static U16 s_map_sector[MENU_STAGES];

void port_load_page_header(unsigned char *header) {
    static const U8 k_per_stage[] = { LEVEL_STAGE_SIZE, LEVEL_TILE_SECTOR, LEVEL_TILE_SECTORS, LEVEL_MAP_SECTOR, LEVEL_MAP_SECTORS };
    int i;
    if (!port_saves_on()) return;
    for (i = 0; i < MENU_STAGES; i++) s_map_sector[i] = get16(header + LEVEL_MAP_SECTOR + i * 2);
    for (i = 0; i < (int)sizeof(k_per_stage); i++) {
        U8 *stages = header + k_per_stage[i];
        put16(stages + (PORT_LOAD_PAGE - 1) * 2, get16(stages + (SOUND_PAGE - 1) * 2));
    }
    put16(header + LEVEL_MAP_SECTOR + (PORT_LOAD_PAGE - 1) * 2, LOAD_PAGE_SECTOR);
}

unsigned short port_load_page_sector(unsigned short sector) {
    return sector == LOAD_PAGE_SECTOR ? s_map_sector[SOUND_PAGE - 1] : sector;
}

/* Takes the lettering away that the page's own is to replace. */
void port_load_page_edit(unsigned short sector, unsigned char *map) {
    U8 *layers, *grid;
    int col, row, cols, rows;
    if (!port_saves_on()) return;
    /* The title page has three backgrounds, which take turns. */
    if (sector == s_map_sector[0] || sector == s_map_sector[4] || sector == s_map_sector[5]) {
        enum { LETTERING = 4, FIRST_ROW = 9 };          /* "password" */
        grid = (U8 *)nth_item(find_item(map, ASSET_MAPS), LETTERING);
        layers = (U8 *)find_item(map, ASSET_LAYERS) + LETTERING * 92;
        cols = get16(layers + 4);
        rows = get16(layers + 6);
        memset(grid + cols * FIRST_ROW * 2, 0, (size_t)cols * (rows - FIRST_ROW) * 2);
    } else if (sector == LOAD_PAGE_SECTOR) {
        enum { LETTERING = 2, TITLE = 3, EXIT_ROW = 6, RETURN_ROW = 8, EXIT_COLS = 7 };
        grid = (U8 *)nth_item(find_item(map, ASSET_MAPS), LETTERING);
        layers = (U8 *)find_item(map, ASSET_LAYERS);
        cols = get16(layers + LETTERING * 92 + 4);
        for (row = 0; row < RETURN_ROW; row++) {
            for (col = 0; col < cols; col++) {
                if (row < EXIT_ROW || col >= EXIT_COLS) put16(grid + (row * cols + col) * 2, 0);
            }
        }
        put16(layers + TITLE * 92 + 0x28, 1);           /* not drawn */
    }
}
