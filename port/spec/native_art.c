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
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "disc.h"
#include "port_runtime.h"
#include "port_saves.h"
#include "title.h"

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

/* ---- the 320x256 pictures ------------------------------------------------- */

/* One of the header's pictures: a loading screen, or Game Over. */
static Image read_picture(int screen) {
    const U8 *header = disc_header(), *entry;
    Image image = { 0, 0, NULL };
    U8 *data;

    if (!header) return image;
    entry = header + HEADER_SCREENS + screen * 16;
    data = read_sectors(get16(entry), get16(entry + 2));
    if (data) image = new_image(320, 256);
    if (image.px && !mdec_picture(data, get16(entry + 2) * 2048u, image.w, image.h, image.px)) {
        port_log("art: cannot read picture %d", screen);
        drop_image(&image);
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

/* ---- the title menu's letters --------------------------------------------- */

/* All of the alphabet is somewhere on the menu's and the results' pages, except Z
 * (make_z).
 * stage 0: the results page after the world-th one. */
typedef struct PenLetter { char c; signed char stage, layer; unsigned char world; Box box; double scale; } PenLetter;
static const PenLetter k_pen[] = {
    { 'A', 0, 4, 4, { 126, 18, 135, 33 }, 1 }, { 'B', 0, 4, 4, { 183, 1, 194, 16 }, 1 },
    { 'C', 0, 4, 4, { 135, 18, 143, 33 }, 1 }, { 'D', 0, 4, 4, { 81, 18, 91, 33 }, 1 },
    { 'E', 0, 4, 4, { 236, 18, 244, 33 }, 1 }, { 'F', 0, 4, 4, { 117, 18, 126, 33 }, 1 },
    { 'G', 0, 4, 4, { 101, 18, 109, 33 }, 1 }, { 'H', 0, 4, 4, { 48, 18, 58, 33 }, 1 },
    { 'I', 4, 2, 0, { 226, 33, 228, 47 }, 1.15 }, { 'J', 4, 2, 0, { 193, 107, 200, 121 }, 1.15 },
    { 'K', 0, 4, 4, { 85, 1, 92, 16 }, 1 }, { 'L', 0, 4, 4, { 102, 1, 110, 16 }, 1 },
    { 'M', 0, 4, 4, { 120, 1, 130, 16 }, 1 }, { 'N', 0, 4, 4, { 140, 1, 149, 16 }, 1 },
    { 'O', 0, 4, 4, { 198, 18, 205, 33 }, 1 }, { 'P', 0, 4, 4, { 219, 18, 226, 33 }, 1 },
    { 'R', 0, 4, 4, { 162, 18, 173, 33 }, 1 }, { 'S', 0, 4, 4, { 74, 1, 84, 16 }, 1 },
    { 'T', 0, 4, 4, { 143, 18, 152, 33 }, 1 }, { 'U', 0, 4, 4, { 94, 1, 101, 16 }, 1 },
    { 'V', 0, 4, 0, { 39, 78, 47, 92 }, 1.25 }, { 'W', 2, 2, 0, { 120, 163, 132, 179 }, 0.92 },
    { 'X', 3, 2, 0, { 59, 65, 64, 79 }, 1.1 }, { 'Y', 0, 4, 4, { 173, 18, 183, 33 }, 1 },
};

static struct { int w; U8 *ink; } s_letters[128];

/* What is left of the letters beside it: small spots, most of them at the edge. */
static void clean_letter(Image *image) {
    enum { DARK = 45, MOST = 32 * 32 };
    static const int k_x[] = { 1, 1, 1, 0, 0, -1, -1, -1 }, k_y[] = { 1, 0, -1, 1, -1, 1, 0, -1 };
    int spot[MOST], stack[MOST], size[MOST + 1] = { 0 }, edge[MOST + 1] = { 0 }, spots = 0, biggest = 0, i, k, n;
    n = image->w * image->h;
    if (n > MOST) return;
    memset(spot, 0, sizeof(spot));
    for (i = 0; i < n; i++) {
        int top = 0;
        if (spot[i] || image->px[i * 4] <= DARK) continue;
        spot[i] = ++spots;
        stack[top++] = i;
        while (top) {
            int j = stack[--top], x = j % image->w, y = j / image->w;
            size[spots]++;
            if (x == 0 || x == image->w - 1) edge[spots] = 1;
            for (k = 0; k < 8; k++) {
                int to = (y + k_y[k]) * image->w + x + k_x[k];
                if (!inside(image, x + k_x[k], y + k_y[k]) || spot[to] || image->px[to * 4] <= DARK) continue;
                spot[to] = spots;
                stack[top++] = to;
            }
        }
        if (size[spots] > biggest) biggest = size[spots];
    }
    for (i = 0; i < n; i++) {
        int x = i % image->w, y = i / image->w, keep = 0;
        for (k = -1; k < 8 && !keep; k++) {
            int tx = k < 0 ? x : x + k_x[k], ty = k < 0 ? y : y + k_y[k], s;
            if (!inside(image, tx, ty)) continue;
            s = spot[ty * image->w + tx];
            keep = s && size[s] >= 4 && !(edge[s] && size[s] * 100 < biggest * 35);
        }
        if (!keep) memset(image->px + i * 4, 0, 3);
    }
}

/* The box in which anything is darker than `dark`. */
static Box dark_box(const Image *image, int dark) {
    Box b = { image->w, image->h, 0, 0 };
    int x, y;
    for (y = 0; y < image->h; y++) for (x = 0; x < image->w; x++) {
        if (at(image, x, y)[0] <= dark) continue;
        if (x < b.l) b.l = x;
        if (y < b.t) b.t = y;
        if (x >= b.r) b.r = x + 1;
        if (y >= b.b) b.b = y + 1;
    }
    return b;
}

/* Keeps a letter, standing on the line. */
static void keep_letter(int c, const Image *from, Box box, double scale) {
    Image cut = new_image(box.r - box.l, box.b - box.t), sized;
    Box dark;
    int x, y, w, h;
    for (y = 0; y < cut.h; y++) for (x = 0; x < cut.w; x++) {
        const U8 *p;
        at(&cut, x, y)[3] = 255;
        if (!inside(from, box.l + x, box.t + y)) continue;
        p = at(from, box.l + x, box.t + y);
        if (p[3] && p[0] >= 14) memset(at(&cut, x, y), p[0], 3);
    }
    clean_letter(&cut);
    dark = dark_box(&cut, 60);
    if (dark.r > dark.l) {
        w = (int)((dark.r - dark.l) * scale + 0.5);
        h = (int)((dark.b - dark.t) * scale + 0.5);
        sized = new_image(w, h);
        paste(&sized, 0, 0, &cut, dark, scale, scale);
        s_letters[c].ink = calloc((size_t)w * TITLE_LETTER_H, 1);
        s_letters[c].w = w;
        for (y = 0; s_letters[c].ink && y < h; y++) for (x = 0; x < w; x++) {
            int ty = TITLE_LINE - h + y;
            if (ty >= 0) s_letters[c].ink[ty * w + x] = at(&sized, x, y)[0];
        }
        drop_image(&sized);
    }
    drop_image(&cut);
}

/* One picture of a sprite file, and where its corner is from the sprite's own place. */
static Image sprite_picture(const U8 *file, int number, int *left, int *top) {
    const U8 *frame = file + get16(file + 2) + number * 36, *runs, *pixels, *palette;
    Image image = new_image(get16(frame + 10), get16(frame + 12));
    int x = 0, y = 0, n;
    *left = (short)get16(frame + 6);
    *top = (short)get16(frame + 8);
    runs = file + get32(file + 4) + get32(frame + 32);
    pixels = runs + 2 + 2 * get16(runs);
    palette = file + get32(file + 8);
    for (n = 0; n < get16(runs); n++) {
        unsigned run = get16(runs + 2 + 2 * n), k;
        if (run & 0x8000) { x = 0; y++; }
        x += run >> 8 & 127;
        for (k = 0; k < (run & 255); k++, x++, pixels++) {
            int colour = get16(palette + *pixels * 2);
            U8 *q;
            if (!inside(&image, x, y) || !*pixels || !colour) continue;
            q = at(&image, x, y);
            q[0] = (U8)((colour & 31) * 255 / 31);
            q[1] = (U8)((colour >> 5 & 31) * 255 / 31);
            q[2] = (U8)((colour >> 10 & 31) * 255 / 31);
            q[3] = 255;
        }
    }
    return image;
}

static void make_letters(void) {
    enum { RESULT_DIGITS = (int)0xE4AC9451, QUIT = (int)0x68C0F413, FIRST_LEVEL = 1 };
    const U8 *header = disc_header(), *level;
    Image page[2] = { { 0, 0, NULL }, { 0, 0, NULL } };
    static const int k_world[2] = { 0, 4 };
    U8 *file;
    int i, x, y;

    if (!header) return;
    for (i = 0; i < 2; i++) {
        const U8 *entry = header + HEADER_RESULTS + k_world[i] * 4;
        U8 *block = read_sectors(get16(entry), get16(entry + 2));
        if (block) page[i] = draw_layer(block, block, 4);
        free(block);
    }
    for (i = 0; i < (int)(sizeof(k_pen) / sizeof(k_pen[0])); i++) {
        const PenLetter *l = &k_pen[i];
        keep_letter(l->c, l->stage ? menu_layer(l->stage, l->layer) : &page[l->world == k_world[1]], l->box, l->scale);
    }
    drop_layers();
    drop_image(&page[0]);
    drop_image(&page[1]);
    file = copy_sprite(get16(header + HEADER_RESULTS), get16(header + HEADER_RESULTS + 2), RESULT_DIGITS, 0);
    for (i = 0; file && i < 10; i++) {
        Image digit = sprite_picture(file, i, &x, &y);
        keep_letter('0' + i, &digit, (Box){ 0, 0, digit.w, digit.h }, 1);
        drop_image(&digit);
    }
    free(file);
    /* The only Q is that of QUIT in the pause menu, which every level has. */
    level = header + FIRST_LEVEL * LEVEL_BYTES;
    file = copy_sprite(get16(level), get16(level + 2), QUIT, 0);
    if (file) {
        Image quit = sprite_picture(file, 0, &x, &y);
        keep_letter('Q', &quit, (Box){ 0, 0, 9, quit.h }, 1);
        drop_image(&quit);
        free(file);
    }
}

/* An N on its side. */
static void make_z(void) {
    enum { WIDTH = 9, HEIGHT = 13 };
    Image n = new_image(TITLE_LINE, s_letters['N'].w);
    Box dark;
    int x, y;
    for (y = 0; y < n.h; y++) for (x = 0; x < n.w; x++) {
        memset(at(&n, x, y), s_letters['N'].ink[(TITLE_LINE - 1 - x) * n.h + y], 3);
        at(&n, x, y)[3] = 255;
    }
    dark = dark_box(&n, 60);
    if (dark.r > dark.l) {
        Image z = new_image(WIDTH, HEIGHT);
        paste(&z, 0, 0, &n, dark, (double)WIDTH / (dark.r - dark.l), (double)HEIGHT / (dark.b - dark.t));
        keep_letter('Z', &z, (Box){ 0, 0, WIDTH, HEIGHT }, 1);
        drop_image(&z);
    }
    drop_image(&n);
}

const unsigned char *port_art_letter(int c, int *w) {
    static int made;
    if (!made) {
        made = 1;
        make_letters();
        if (s_letters['N'].ink) make_z();
    }
    if (c < 0 || c >= 128 || !s_letters[c].ink) return NULL;
    *w = s_letters[c].w;
    return s_letters[c].ink;
}

/* The font that the game's debug menu prints with (FntLoad): 16 letters in a row, 8x8, four
 * bits to a point, after a palette of 512 bytes. It is part of the program itself. */
const unsigned char *port_art_debug_letter(int c) {
    enum { FONT = 0x8009F630, ACROSS = 16 };
    static unsigned char ink[64];
    const U8 *pixels = (const U8 *)(uintptr_t)FONT + 512;
    int x, y;
    if (c <= ' ' || c >= 96) return NULL;
    c -= ' ';
    for (y = 0; y < 8; y++) {
        const U8 *row = pixels + (c / ACROSS * 8 + y) * ACROSS * 4 + c % ACROSS * 4;
        for (x = 0; x < 8; x++) ink[y * 8 + x] = (row[x / 2] >> (x & 1) * 4) & 15 ? 255 : 0;
    }
    return ink;
}

/* SKULLMONKEYS in clay, without the words on the same page, and with the skull that
 * is its O: a sprite, which the title page puts at 159, 168. */
unsigned char *port_art_logo(int *w, int *h) {
    enum { STAGE = 1, LETTERING = 4, BOTTOM = 64, LAYER_X = 48, LAYER_Y = 32, SKULL_X = 159, SKULL_Y = 168,
           LOGO_SKULL = 0x0005C699 };
    const Image *page = menu_layer(STAGE, LETTERING);
    const U8 *level = disc_header();
    Image logo;
    U8 *file;
    int left, top;
    if (!page->px) return NULL;
    logo = new_image(page->w, BOTTOM);
    paste(&logo, 0, 0, page, (Box){ 0, 0, page->w, BOTTOM }, 1, 1);
    drop_layers();
    file = copy_sprite(get16(level + LEVEL_MAP_SECTOR), get16(level + LEVEL_MAP_SECTORS), LOGO_SKULL, 0);
    if (file) {
        Image skull = sprite_picture(file, 0, &left, &top);
        paste(&logo, SKULL_X + left - LAYER_X, SKULL_Y + top - LAYER_Y, &skull, (Box){ 0, 0, skull.w, skull.h }, 1, 1);
        drop_image(&skull);
        free(file);
    }
    *w = logo.w;
    *h = logo.h;
    return logo.px;
}
