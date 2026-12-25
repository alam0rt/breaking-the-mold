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
#include "library.h"
#include "port_runtime.h"
#include "port_saves.h"
#include "native_art.h"

extern int CdBLB_ReadSectors(U16 sector, U16 count, U8 *to);

static void put16(U8 *p, unsigned v) { p[0] = (U8)v; p[1] = (U8)(v >> 8); }
static void put32(U8 *p, U32 v) { put16(p, v); put16(p + 2, v >> 16); }

/* ---- reading the disc ----------------------------------------------------- */

U8 *art_read_source(int release, unsigned sector, unsigned count) {
    U8 *block = malloc(count * 2048 + 1);
    if (block && (release < 0 ? CdBLB_ReadSectors((U16)sector, (U16)count, block)
                              : library_read(release, sector, count, block))) return block;
    free(block);
    return NULL;
}

U8 *art_read_sectors(unsigned sector, unsigned count) {
    return art_read_source(-1, sector, count);
}

const U8 *art_disc_header(void) {
    static U8 *header;
    if (!header) header = art_read_sectors(0, 2);
    return header;
}

/* One item of a {count, {number, size, offset} ...} list. */
const U8 *art_item(const U8 *list, U32 number, U32 *size, int *index) {
    U32 i, n = list ? get32(list) : 0;
    for (i = 0; i < n && i < 5000; i++) {
        const U8 *entry = list + 4 + 12 * i;
        if (get32(entry) != number) continue;
        if (size) *size = get32(entry + 4);
        if (index) *index = (int)i;
        return list + get32(entry + 8);
    }
    return NULL;
}
static const U8 *find_item(const U8 *list, U32 number) { return art_item(list, number, NULL, NULL); }
static const U8 *nth_item(const U8 *list, U32 n) { return list + get32(list + 12 + 12 * n); }

/* ---- pictures in memory --------------------------------------------------- */

Image art_new_image(int w, int h) {
    Image image = { w, h, calloc((size_t)w * h, 4) };
    if (!image.px) image.w = image.h = 0;
    return image;
}
void art_drop_image(Image *image) {
    free(image->px);
    memset(image, 0, sizeof(*image));
}

/* Puts a part of one picture on another, scaled. Every pixel is the mean of
 * what it covers. */
void art_paste(Image *to, int left, int top, const Image *from, Box box, double sx, double sy) {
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
Image art_draw_layer(const U8 *tiles, const U8 *maps, int layer) {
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
    image = art_new_image(cols * 16, rows * 16);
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

Image art_read_menu_layer(int release, const U8 *level, int stage, int layer) {
    const int i = (stage - 1) * 2;
    Image image = { 0, 0, NULL };
    U8 *tiles = art_read_source(release, get16(level + LEVEL_TILE_SECTOR + i), get16(level + LEVEL_TILE_SECTORS + i));
    U8 *maps = art_read_source(release, get16(level + LEVEL_MAP_SECTOR + i), get16(level + LEVEL_MAP_SECTORS + i));
    if (tiles && maps) image = art_draw_layer(tiles, maps, layer);
    free(tiles);
    free(maps);
    return image;
}

const Image *art_menu_layer(int stage, int layer) {
    Image *image = &s_layers[stage][layer];
    const U8 *level = art_disc_header();            /* the menu is the first level */
    if (!image->px && level) *image = art_read_menu_layer(-1, level, stage, layer);
    return image;
}
void art_drop_layers(void) {
    int i, j;
    for (i = 0; i <= MENU_STAGES; i++) for (j = 0; j < MENU_LAYERS; j++) art_drop_image(&s_layers[i][j]);
}

/* ---- the 320x256 pictures ------------------------------------------------- */

/* One of the header's pictures: a loading screen, or Game Over. */
static Image read_picture(int screen) {
    const U8 *header = art_disc_header(), *entry;
    Image image = { 0, 0, NULL };
    U8 *data;

    if (!header) return image;
    entry = header + HEADER_SCREENS + screen * 16;
    data = art_read_sectors(get16(entry), get16(entry + 2));
    if (data) image = art_new_image(320, 256);
    if (image.px && !mdec_picture(data, get16(entry + 2) * 2048u, image.w, image.h, image.px)) {
        port_log("art: cannot read picture %d", screen);
        art_drop_image(&image);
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
    const U8 *header = art_disc_header();
    U8 *block = header ? art_read_sectors(get16(header + HEADER_RESULTS), get16(header + HEADER_RESULTS + 2)) : NULL;
    Image image = { 0, 0, NULL };
    if (block) image = art_draw_layer(block, block, 4);
    free(block);
    return image;
}

static int make_label(U32 id, const Letter *letters, int count, int gap) {
    Image all = art_new_image(160, 32), ink, results = { 0, 0, NULL };
    int right = 0, bottom = 0, i, x, y, ok;
    for (i = 0; i < count; i++) {
        const Letter *l = &letters[i];
        const Image *from;
        if (!l->box.r) {
            right += l->box.l;
            continue;
        }
        if (!l->stage && !results.px) results = results_layer();
        from = l->stage ? art_menu_layer(l->stage, l->layer) : &results;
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
    ink = art_new_image(right, bottom);
    for (y = 0; y < ink.h; y++) memcpy(at(&ink, 0, y), at(&all, 0, y), (size_t)ink.w * 4);
    ok = bottom && make_sprite(id, &ink, 1);
    art_drop_image(&all);
    art_drop_image(&ink);
    art_drop_image(&results);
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
    Image title = art_new_image(224, 80), game = cut_game();
    int i, ok;
    for (i = 0; i < 4; i++) {
        art_paste(&title, k_letters[i].x, k_letters[i].y, art_menu_layer(k_letters[i].stage, k_letters[i].layer),
              k_letters[i].box, k_letters[i].sx, k_letters[i].sy);
    }
    art_paste(&title, 110, 2, &game, (Box){ 78, 14, 224, 126 }, 0.74, 0.68);
    ok = game.px && make_sprite(PORT_SPR_LOAD_GAME_TITLE, &title, 0);
    art_drop_image(&title);
    art_drop_image(&game);
    return ok;
}

/* ---- from sprites on the disc --------------------------------------------- */

/* A sprite of one block, copied and given another number. */
U8 *art_copy_sprite(unsigned sector, unsigned sectors, U32 id, U32 new_id) {
    U8 *block = art_read_sectors(sector, sectors), *copy = NULL;
    U32 i, size;
    const U8 *file = art_item(find_item(block, ASSET_SPRITES), id, &size, NULL);
    if (file) {
        copy = malloc(size);
        if (copy) memcpy(copy, file, size);
        for (i = 0; copy && i < get16(copy); i++) if (get32(copy + 12 + 12 * i) == id) put32(copy + 12 + 12 * i, new_id);
    }
    free(block);
    return copy;
}

static int make_digits(void) {
    enum { RESULT_DIGITS = (int)0xE4AC9451 };
    const U8 *header = art_disc_header();
    U8 *file = art_copy_sprite(get16(header + HEADER_RESULTS), get16(header + HEADER_RESULTS + 2), RESULT_DIGITS, PORT_SPR_DIGITS);
    if (!file) return 0;
    add_sprite(PORT_SPR_DIGITS, file);
    return 1;
}

/* "NOT USED" is on the controls page, for a button that does nothing. */
static int make_not_used(void) {
    enum { LAYOUT_PICTURE = (int)0x81100030, STAGE = 3 };
    static const Box k_where = { 61, 22, 86, 48 };
    const U8 *level = art_disc_header(), *frame, *runs, *pixels, *palette;
    const int i = (STAGE - 1) * 2;
    U8 *file = art_copy_sprite(get16(level + LEVEL_MAP_SECTOR + i), get16(level + LEVEL_MAP_SECTORS + i), LAYOUT_PICTURE, 0);
    Image all, sign;
    int x = 0, y = 0, n, ok;
    if (!file) return 0;
    frame = file + get16(file + 2);
    all = art_new_image(get16(frame + 10), get16(frame + 12));
    sign = art_new_image(k_where.r - k_where.l, k_where.b - k_where.t);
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
    art_paste(&sign, 0, 0, &all, k_where, 1, 1);
    ok = make_sprite(PORT_SPR_NOT_USED, &sign, 1);
    art_drop_image(&all);
    art_drop_image(&sign);
    free(file);
    return ok;
}

/* The picture shown while a level loads. It has the name of the world on it. */
Image art_loading_picture(int level) {
    const U8 *header = art_disc_header();
    Image none = { 0, 0, NULL };
    int step;
    for (step = 1; header && step < header[HEADER_STEPS]; step++) {
        const U8 *entry = header + header[HEADER_ARGS + step] * LEVEL_BYTES;
        if (header[HEADER_KINDS + step] != STEP_IS_LEVEL || entry[LEVEL_INDEX] != level) continue;
        if (header[HEADER_KINDS + step - 1] == STEP_IS_SCREEN) return read_picture(header[HEADER_ARGS + step - 1]);
    }
    return none;
}
static int make_world(int level) {
    Image picture = art_loading_picture(level), small;
    int ok;
    if (!picture.px) return 0;
    small = art_new_image(96, 77);
    art_paste(&small, 0, 0, &picture, (Box){ 0, 0, 320, 256 }, 96 / 320.0, 77 / 256.0);
    ok = make_sprite((U32)PORT_SPR_WORLD + level, &small, 0);
    art_drop_image(&picture);
    art_drop_image(&small);
    return ok;
}

int port_art_make(unsigned int id) {
    int ok = 0;
    if (id < PORT_SPR_LOAD_GAME || id >= PORT_SPR_LOAD_GAME + TABLE_SIZE || !art_disc_header()) return 0;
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
    art_drop_layers();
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

/* ---- the results screen without a password -------------------------------- */

/* The tray for the password is part of the clay board. Its place is filled with the
 * clay above it, mirrored, and the light is made to agree along the edges: the
 * difference there is spread evenly over the inside. */
static const U8 *clay_above(const Image *board, Box hole, int x, int y) {
    int up = y < hole.t ? hole.t - 1 - y : y - hole.t;      /* rows from the hole's edge */
    up %= 2 * hole.t;
    if (up >= hole.t) up = 2 * hole.t - 1 - up;
    return at(board, x, hole.t - 1 - up);
}
static int fill_with_clay(Image *board, Box hole) {
    enum { TURNS = 2000 };
    const int w = hole.r - hole.l + 2, h = hole.b - hole.t + 2;     /* with the edge */
    float *diff = calloc((size_t)w * h * 3, sizeof(float));
    int x, y, c, i, turn;
    if (!diff) return 0;
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            const int bx = hole.l - 1 + x, by = hole.t - 1 + y;
            if (x && y && x < w - 1 && y < h - 1) continue;
            for (c = 0; c < 3; c++) diff[(y * w + x) * 3 + c] = (float)at(board, bx, by)[c] - clay_above(board, hole, bx, by)[c];
        }
    }
    for (turn = 0; turn < TURNS; turn++) {
        for (y = 1; y < h - 1; y++) {
            for (i = (y * w + 1) * 3; i < (y * w + w - 1) * 3; i++) {
                float mean = (diff[i - 3] + diff[i + 3] + diff[i - w * 3] + diff[i + w * 3]) / 4;
                diff[i] += (mean - diff[i]) * 1.9f;         /* over the mark: gets there sooner */
            }
        }
    }
    for (y = 1; y < h - 1; y++) {
        for (x = 1; x < w - 1; x++) {
            const int bx = hole.l - 1 + x, by = hole.t - 1 + y;
            const U8 *clay = clay_above(board, hole, bx, by);
            for (c = 0; c < 3; c++) at(board, bx, by)[c] = (U8)fmaxf(0, fminf(255, clay[c] + diff[(y * w + x) * 3 + c] + 0.5f));
        }
    }
    free(diff);
    return 1;
}

void port_results_edit(unsigned short sector, unsigned char *page) {
    enum { BOARD = 3, COLS = 20, SCREENS = 16, CLAY_ROWS = 3 };     /* the 17th has no tray */
    static const Box k_tray = { 178, 54, 308, 133 };     /* and its shadow */
    const U8 *disc = art_disc_header(), *layer, *grid, *which, *palette;
    U8 *pixels, used[256] = { 0 };
    Image board;
    int i, x, y;
    if (port_passwords() || !disc) return;
    for (i = 0; i < SCREENS && get16(disc + HEADER_RESULTS + i * 4) != sector; i++) {}
    if (i == SCREENS) return;
    layer = find_item(page, ASSET_LAYERS);
    if (!layer || get16(layer + BOARD * 92 + 4) != COLS) return;
    board = art_draw_layer(page, page, BOARD);
    if (!board.px) return;
    grid = nth_item(find_item(page, ASSET_MAPS), BOARD);
    pixels = (U8 *)find_item(page, ASSET_PIXELS);
    which = find_item(page, ASSET_TILE_PALETTES);
#define TILE(x, y) ((get16(grid + ((y) / 16 * COLS + (x) / 16) * 2) & 0x7FF) - 1)
#define PIXEL(x, y) pixels[TILE(x, y) * 256 + (y) % 16 * 16 + (x) % 16]
    palette = nth_item(find_item(page, ASSET_PALETTES), which[TILE(k_tray.l, k_tray.t)]);
    for (y = 0; y < CLAY_ROWS * 16; y++) for (x = k_tray.l; x < k_tray.r; x++) used[PIXEL(x, y)] = 1;
    if (fill_with_clay(&board, k_tray)) {
        for (y = k_tray.t; y < k_tray.b; y++) {
            for (x = k_tray.l; x < k_tray.r; x++) {
                const U8 *want = at(&board, x, y);
                int best = -1, least = 0;
                for (i = 0; i < 256; i++) {                 /* the clay's own colours */
                    int colour = get16(palette + i * 2), r, g, b, off;
                    if (!used[i] || !colour) continue;
                    r = (colour & 31) * 255 / 31 - want[0];
                    g = (colour >> 5 & 31) * 255 / 31 - want[1];
                    b = (colour >> 10 & 31) * 255 / 31 - want[2];
                    off = r * r + g * g + b * b;
                    if (best < 0 || off < least) { best = i; least = off; }
                }
                if (best >= 0) PIXEL(x, y) = (U8)best;
            }
        }
    }
#undef PIXEL
#undef TILE
    art_drop_image(&board);
}
