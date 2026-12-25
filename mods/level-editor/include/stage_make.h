/* =============================================================================
 * stage_make.h  --  to make a map in memory, out of the player's disc
 * =============================================================================
 * For the one C file of a map (own_stage.h) to include: all of it is static, so each has
 * its own. First comes begin(), then a list of tiles, taken from the disc or drawn, and layers
 * that refer to it; at the end finish() brings all of it into the form of a stage on the disc.
 *
 * The console's memory for tiles has 16 rows of 176 cells. A tile of 256 colours takes
 * two, one of 16 colours one, so what is drawn here has 15 shades and is dithered.
 * What has to be there comes first, in case the memory for tiles is not enough.
 *
 * MAKE_GROUND, MAKE_GROUND_END: the layers that put_piece takes, unless the piece says.
 * ========================================================================== */
#ifndef STAGE_MAKE_H
#define STAGE_MAKE_H
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "own_stage.h"
#include "stage.h"

typedef unsigned char U8;
typedef unsigned short U16;
typedef unsigned U32;

#define UNUSED __attribute__((unused)) static
enum { MOST_TILES = 2816, MOST_CELLS = 2790, MOST_PALETTES = 18, ONE = 0x10000 };
enum { SOLID, SEE_THROUGH };                /* tile flags */
enum { ADDED = 1 };                         /* StageLayer::kind: light on what is behind */

static U32 s_seed;
UNUSED int roll(int n) { s_seed = s_seed * 1103515245u + 12345u; return (int)((s_seed >> 16 & 0x7FFF) * (U32)n >> 15); }
UNUSED float limit(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

/* ---- tiles ---------------------------------------------------------------- */

typedef struct Tile { U8 px[256]; U8 small, palette, flags; } Tile;
static Tile *s_tiles;                       /* from 1; 0 = nothing there */
static int s_tileCount, s_cells;
static U16 s_palettes[MOST_PALETTES][256];
static U8 s_motion[MOST_PALETTES][4];
static int s_paletteCount;

UNUSED int add_tile(const U8 *px, int small, int palette, int flags) {
    Tile *t;
    if (s_tileCount >= MOST_TILES - 1 || s_cells + 2 - small > MOST_CELLS) { s_cells += 2 - small; return 0; }
    s_cells += 2 - small;
    t = &s_tiles[++s_tileCount];
    memcpy(t->px, px, small ? 128 : 256);
    t->small = (U8)small;
    t->palette = (U8)palette;
    t->flags = (U8)flags;
    return s_tileCount;
}

/* A stage whose tiles are used. */
typedef struct Source { Stage *stage; U16 made[4096]; signed char palette[32]; } Source;

UNUSED int palette_from(Source *s, int n) {
    if (s->palette[n] < 0) {
        const U8 *p = stage_asset(s->stage->tileFile, 400, 0);
        U32 at;
        memcpy(&at, p + 4 + n * 12 + 8, 4);
        memcpy(s_palettes[s_paletteCount], p + at, 512);
        s->palette[n] = (signed char)s_paletteCount++;
    }
    return s->palette[n];
}
UNUSED int tile_from(Source *s, int n) {
    const Stage *g = s->stage;
    int big = g->header.bigTiles;
    if (n < 1 || n > big + g->header.smallTiles) return 0;
    if (!s->made[n]) {
        const U8 *px = stage_asset(g->tileFile, 300, 0), *palettes = stage_asset(g->tileFile, 301, 0), *flags = stage_asset(g->tileFile, 302, 0);
        int small = n > big;
        px += small ? big * 256 + (n - 1 - big) * 128 : (n - 1) * 256;
        s->made[n] = (U16)add_tile(px, small, palette_from(s, palettes[n - 1]), flags[n - 1] & SEE_THROUGH);
    }
    return s->made[n];
}
UNUSED int cell_of(const Source *s, int layer, int x, int y) {
    const StageLayer *l = &s->stage->layers[layer];
    x -= l->l;
    y -= l->t;
    return x < 0 || y < 0 || x >= l->r || y >= l->b ? 0 : s->stage->cells[layer][y * l->r + x];
}
UNUSED void open_source(Source *s, const char *id, int stage) {
    StageLevel levels[32];
    int i, n = stage_levels(levels, 32);
    memset(s, 0, sizeof(*s));
    memset(s->palette, -1, sizeof(s->palette));
    for (i = 0; i < n; i++) if (!strcmp(levels[i].id, id)) s->stage = stage_open(i, stage);
}

/* ---- pictures that are drawn here ------------------------------------------ */

typedef struct Art { int w, h; float *v; U8 *there; } Art;      /* v: 0 to 1 */
UNUSED Art new_art(int w, int h) {
    Art a = { w, h, calloc((size_t)(w * h), sizeof(float)), calloc((size_t)(w * h), 1) };
    return a;
}
UNUSED void drop_art(Art *a) { free(a->v); free(a->there); }

/* In 15 shades. Where it is not `there`, or `dark` and next to nothing, one sees through it. */
UNUSED void art_tiles(const Art *a, int palette, int flags, int dark, U16 *to) {
    static const U8 k_order[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    int tx, ty, x, y;
    for (ty = 0; ty < a->h / 16; ty++) for (tx = 0; tx < a->w / 16; tx++) {
        U8 px[128] = { 0 };
        int any = 0;
        for (y = 0; y < 16; y++) for (x = 0; x < 16; x++) {
            int at = (ty * 16 + y) * a->w + tx * 16 + x, shade;
            float v = limit(a->v[at], 0, 1) * (dark ? 15 : 14) + (k_order[y & 3][x & 3] + 0.5f) / 16;
            if (!a->there[at]) continue;
            shade = (int)v + !dark;
            if (shade > 15) shade = 15;
            any |= shade;
            px[y * 8 + x / 2] |= (U8)(shade << (x & 1) * 4);
        }
        to[ty * (a->w / 16) + tx] = any ? (U16)add_tile(px, 1, palette, flags) : 0;
    }
}

/* From one colour over others to the last, 15 of them. `light`: it is added to what is behind. */
UNUSED int ramp(const float (*c)[3], int n, int light) {
    int i, k;
    for (i = 0; i < 15; i++) {
        float at = (float)i / 14 * (float)(n - 1);
        int a = (int)at, v[3];
        if (a > n - 2) a = n - 2;
        for (k = 0; k < 3; k++) v[k] = (int)(limit(c[a][k] + (c[a + 1][k] - c[a][k]) * (at - (float)a), 0, 255) / 8.0f);
        s_palettes[s_paletteCount][i + 1] = (U16)(v[0] | v[1] << 5 | v[2] << 10 | (light ? 0x8000 : 0));
        if (!light && !s_palettes[s_paletteCount][i + 1]) s_palettes[s_paletteCount][i + 1] = 0x0400;
    }
    return s_paletteCount++;
}

/* Smooth noise that repeats every w by h steps. */
UNUSED float lattice(int x, int y, int w, int h, int salt) {
    U32 n = (U32)((x % w + w) % w) * 374761393u + (U32)((y % h + h) % h) * 668265263u + (U32)salt * 2246822519u;
    n = (n ^ n >> 13) * 1274126177u;
    return (float)((n ^ n >> 16) & 0xFFFF) / 65535.0f;
}
UNUSED float noise(float x, float y, int w, int h, int salt) {
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - (float)ix, fy = y - (float)iy, a, b;
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    a = lattice(ix, iy, w, h, salt) * (1 - fx) + lattice(ix + 1, iy, w, h, salt) * fx;
    b = lattice(ix, iy + 1, w, h, salt) * (1 - fx) + lattice(ix + 1, iy + 1, w, h, salt) * fx;
    return a * (1 - fy) + b * fy;
}
/* u, v: 0 to 1 over the whole picture. */
UNUSED float clouds(float u, float v, int w, int h, int salt) {
    float sum = 0, part = 0.5f;
    int i;
    for (i = 0; i < 6; i++, w *= 2, h *= 2, part /= 2) sum += part * noise(u * (float)w, v * (float)h, w, h, salt + i);
    return sum;
}

/* How light a point of a layer is, in pixels from its corner; -1 = nothing there. */
UNUSED float light_at(const Source *s, int layer, int x, int y) {
    const Stage *g = s->stage;
    const U8 *px = stage_asset(g->tileFile, 300, 0), *palettes = stage_asset(g->tileFile, 301, 0), *list = stage_asset(g->tileFile, 400, 0);
    int n = cell_of(s, layer, g->layers[layer].l + x / 16, g->layers[layer].t + y / 16) & 0xFFF, big = g->header.bigTiles, v;
    U16 c;
    U32 at;
    if (!n || x < 0 || y < 0) return -1;
    x %= 16;
    y %= 16;
    if (n <= big) v = px[(n - 1) * 256 + y * 16 + x];
    else v = px[big * 256 + (n - 1 - big) * 128 + y * 8 + x / 2] >> (x & 1) * 4 & 15;
    memcpy(&at, list + 4 + palettes[n - 1] * 12 + 8, 4);
    memcpy(&c, list + at + v * 2, 2);
    return c ? (float)((c & 31) + (c >> 5 & 31) + (c >> 10 & 31)) / 93.0f : -1;
}

/* The first frame of a sprite: how light each point is. */
UNUSED Art sprite_light(const Stage *s, U32 id) {
    const U8 *f = stage_sprite(s, id), *at, *runs, *palette, *data;
    Art a = { 0, 0, 0, 0 };
    U16 head[2], n, i, size[2];
    U32 where[2], run;
    int x = 0, y = 0;
    if (!f) return a;
    memcpy(head, f, 4);
    memcpy(where, f + 4, 8);
    at = f + head[1];
    memcpy(size, at + 10, 4);
    memcpy(&run, at + 32, 4);
    a = new_art(size[0], size[1]);
    runs = f + where[0] + run;
    palette = f + where[1];
    memcpy(&n, runs, 2);
    data = runs + 2 + n * 2;
    for (i = 0; i < n; i++) {
        U16 r;
        int k;
        memcpy(&r, runs + 2 + i * 2, 2);
        if (r & 0x8000) { x = 0; y++; }
        x += r >> 8 & 127;
        for (k = 0; k < (r & 255); k++, x++, data++) {
            U16 c;
            memcpy(&c, palette + *data * 2, 2);
            if (x < a.w && y < a.h && *data) a.v[y * a.w + x] = (float)((c & 31) + (c >> 5 & 31) + (c >> 10 & 31)) / 93.0f;
        }
    }
    return a;
}
UNUSED float smooth_at(const Art *a, float x, float y) {
    int ix = (int)floorf(x), iy = (int)floorf(y), i, j;
    float fx = x - (float)ix, fy = y - (float)iy, sum = 0;
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    for (j = 0; j < 2; j++) for (i = 0; i < 2; i++) {
        if (ix + i < 0 || iy + j < 0 || ix + i >= a->w || iy + j >= a->h) continue;
        sum += a->v[(iy + j) * a->w + ix + i] * (i ? fx : 1 - fx) * (j ? fy : 1 - fy);
    }
    return sum;
}

/* ---- the map --------------------------------------------------------------- */

static Stage *s_stage;                      /* what is being made */

UNUSED int new_layer(int l, int t, int w, int h, int z, float scroll) {
    int i = s_stage->layerCount++, k;
    StageLayer *n = &s_stage->layers[i];
    memset(n, 0, sizeof(*n));
    n->l = (short)l; n->t = (short)t; n->r = (short)w; n->b = (short)h;
    n->w = (short)(l + w);
    n->h = (short)(t + h);
    n->z = (short)z;
    n->scrollX = n->scrollY = (int)(scroll * ONE);
    for (k = 0; k < 16 * 3; k++) n->colours[k / 3][k % 3] = 64;
    s_stage->cells[i] = calloc((size_t)(w * h) + 1, 2);
    return i;
}
UNUSED void repeats(int layer) { s_stage->layers[layer].repeatX = 1; s_stage->layers[layer].repeatY = 256; }
UNUSED void tint(int layer, int i, int r, int g, int b) {
    U8 *c = s_stage->layers[layer].colours[i];
    c[0] = (U8)r; c[1] = (U8)g; c[2] = (U8)b;
}
UNUSED void tint_all(int layer, int r, int g, int b) {
    int i;
    for (i = 0; i < 16; i++) {
        U8 *c = s_stage->layers[layer].colours[i];
        tint(layer, i, c[0] * r / 64, c[1] * g / 64, c[2] * b / 64);
    }
}
UNUSED void put(int layer, int x, int y, int cell) {
    const StageLayer *l = &s_stage->layers[layer];
    if (l->repeatX) {
        x = (x % l->r + l->r) % l->r;
        y = (y % l->b + l->b) % l->b;
    }
    if (cell & 0xFFF && x >= 0 && y >= 0 && x < l->r && y < l->b) s_stage->cells[layer][y * l->r + x] = (U16)cell;
}
UNUSED void put_art(int layer, int x, int y, const U16 *tiles, int w, int h) {
    int i, j;
    for (j = 0; j < h; j++) for (i = 0; i < w; i++) put(layer, x + i, y + j, tiles[j * w + i]);
}
typedef struct Piece { int from, x, y, w, h; } Piece;      /* layer 0 = MAKE_GROUND to MAKE_GROUND_END */
UNUSED void put_piece(Source *s, const Piece *p, int layer, int x, int y) {
    int i, j, k;
    for (k = p->from ? p->from : MAKE_GROUND; k <= (p->from ? p->from : MAKE_GROUND_END); k++) for (j = 0; j < p->h; j++) for (i = 0; i < p->w; i++) {
        int cell = cell_of(s, k, p->x + i, p->y + j);
        put(layer, x + i, y + j, tile_from(s, cell & 0xFFF) | (cell & 0xF000));
    }
}
/* With the ground to walk on. */
UNUSED void place(Source *s, const Piece *p, int layer, int x, int y) {
    int i, j;
    put_piece(s, p, layer, x, y);
    for (j = 0; j < p->h; j++) for (i = 0; i < p->w; i++) {
        int kind = stage_kind_at(s->stage, p->x + i, p->y + j);
        if (kind) stage_set_kind(s_stage, x + i, y + j, kind);
    }
}
UNUSED void thing(int type, int layer, int x, int y) {
    StageObject *o = &s_stage->objects[s_stage->objectCount++];
    int side = type == 10 && layer == 2 ? 40 : 8;
    memset(o, 0, sizeof(*o));
    o->x = (short)x; o->y = (short)y;
    o->l = (short)(x - side); o->r = (short)(x + side); o->t = (short)(y - side); o->b = (short)(y + side);
    o->type = (U16)type;
    o->layer = (U8)layer;
}
/* Clayballs in a bow; column, row: its ends. */
UNUSED void bow(int column, int row, int n, int high) {
    int i;
    for (i = 0; i < n; i++) {
        float t = n > 1 ? (float)i / (float)(n - 1) * 2 - 1 : 0;
        thing(2, 2, column * 16 + i * 24, row * 16 - (int)((float)high * (1 - t * t)));
    }
}

/* ---- stars ------------------------------------------------------------------- */

enum { STAR_DOTS = 14, STAR_SPARKS = 6, STAR_GLINTS = 3, STARS = STAR_DOTS + STAR_SPARKS + STAR_GLINTS };
/* First tiles with a few points, then with a small star, then with a large one. They twinkle, and
 * are light: for an ADDED layer. */
UNUSED void star_tiles(int *tiles) {
    static const U8 k_twinkle[12] = { 31, 31, 30, 27, 20, 12, 9, 14, 22, 28, 31, 31 };
    int palette = s_paletteCount++, i, k, n = 0;
    U16 *c = s_palettes[palette];
    /* 1 to 12 go round; 13 to 15 stay: the rays. */
    for (i = 0; i < 12; i++) c[1 + i] = (U16)(k_twinkle[i] * 0x421);
    c[13] = 11 * 0x421; c[14] = 6 * 0x421; c[15] = 18 * 0x421;
    for (i = 1; i < 16; i++) c[i] |= 0x8000;            /* light: a dim star is no dark spot on a cloud */
    s_motion[palette][0] = 1; s_motion[palette][1] = 1; s_motion[palette][2] = 12; s_motion[palette][3] = 5;
    for (i = 0; i < STARS; i++) {
        U8 px[128] = { 0 };
        #define DOT(x, y, v) px[(y) * 8 + (x) / 2] = (U8)((px[(y) * 8 + (x) / 2] & (0xF0 >> ((x) & 1) * 4)) | (v) << ((x) & 1) * 4)
        if (i < STAR_DOTS) {
            for (k = 1 + roll(3); k; k--) { int x = roll(16), y = roll(16), v = roll(3) ? 13 + roll(2) : 1 + roll(12); DOT(x, y, v); }
        } else if (i < STAR_DOTS + STAR_SPARKS) {
            int x = 2 + roll(12), y = 2 + roll(12), v = 1 + roll(12);
            DOT(x, y, v); DOT(x + 1, y, 14); DOT(x - 1, y, 14); DOT(x, y + 1, 14); DOT(x, y - 1, 14);
        } else {
            int size = 4 + i % 3 + (i % 3 == 2), v = 1 + roll(12);
            for (k = 1; k <= size && k < 8; k++) {
                int ray = k * 3 < size ? 15 : k * 3 < size * 2 ? 13 : 14;
                DOT(8 + k, 8, ray); DOT(8 - k, 8, ray); DOT(8, 8 + k, ray); DOT(8, 8 - k, ray);
            }
            DOT(8, 8, v); DOT(9, 9, 14); DOT(7, 7, 14); DOT(9, 7, 14); DOT(7, 9, 14);
        }
        #undef DOT
        tiles[n++] = add_tile(px, 1, palette, SEE_THROUGH);
    }
}

/* ---- in the form of the disc ------------------------------------------------- */

typedef struct Item { U32 number; const void *data; U32 size; } Item;
UNUSED U8 *pack(const Item *items, int n, U32 *total) {
    U32 at = 4 + (U32)n * 12, i;
    U8 *to;
    for (i = 0; i < (U32)n; i++) at += (items[i].size + 3) & ~3u;
    to = calloc(at + 64, 1);
    if (total) *total = at;
    memcpy(to, &n, 4);
    for (at = 4 + (U32)n * 12, i = 0; i < (U32)n; i++) {
        U32 item[3] = { items[i].number, items[i].size, at };
        memcpy(to + 4 + i * 12, item, 12);
        if (items[i].size) memcpy(to + at, items[i].data, items[i].size);
        at += (items[i].size + 3) & ~3u;
    }
    return to;
}
/* All sprites of several lists; the first with a number is the one. */
UNUSED U8 *all_sprites(const U8 *const *lists, int n, U32 *total) {
    static Item items[2000];
    int count = 0, k, j;
    U32 i, many;
    for (k = 0; k < n; k++) if (lists[k]) for (memcpy(&many, lists[k], 4), i = 0; i < many && count < 2000; i++) {
        U32 e[3];
        memcpy(e, lists[k] + 4 + i * 12, 12);
        for (j = 0; j < count && items[j].number != e[0]; j++) { }
        if (j == count) items[count++] = (Item){ e[0], lists[k] + e[2], e[1] };
    }
    return pack(items, count, total);
}

static U8 *s_tileFile, *s_mapFile;
static U32 s_tileFileSize, s_mapFileSize, s_levelFileSize;
static OwnData s_data;

UNUSED U8 *file_copy(const U8 *from, U32 size) {
    U8 *to = calloc(size + 2048, 1);
    memcpy(to, from, size);
    return to;
}
UNUSED U32 file_size(const U8 *file) {      /* of one from the disc */
    U32 n, i, end = 0, e[3];
    memcpy(&n, file, 4);
    for (i = 0; i < n && i < 64; i++) {
        memcpy(e, file + 4 + i * 12, 12);
        if (e[1] + e[2] > end) end = e[1] + e[2];
    }
    return end;
}

static U16 s_place[MOST_TILES];             /* where each tile is in the end */
/* `base`: whose sprites for the whole level it has. `lists`: more of them, the first with a number counts. */
UNUSED void finish(const Source *base, const U8 *const *lists, int listCount) {
    int i, k, small, n = 0, big = 0;
    U8 *px = calloc((size_t)s_tileCount + 1, 256), *palettes = calloc((size_t)s_tileCount + 1, 1), *flags = calloc((size_t)s_tileCount + 1, 1), *to = px;
    U8 *paletteList, *sprites;
    U32 paletteSize, spriteSize;
    Item list[MOST_PALETTES];
    StageView view;
    /* The large ones come first. */
    for (small = 0; small < 2; small++) for (i = 1; i <= s_tileCount; i++) if (s_tiles[i].small == small) {
        int size = small ? 128 : 256;
        memcpy(to, s_tiles[i].px, (size_t)size);
        to += size;
        palettes[n] = s_tiles[i].palette;
        flags[n] = (U8)(s_tiles[i].flags | small << 1);
        s_place[i] = (U16)++n;
        big += !small;
    }
    for (i = 0; i < s_stage->layerCount; i++) for (k = 0; k < s_stage->layers[i].r * s_stage->layers[i].b; k++) {
        U16 *c = &s_stage->cells[i][k];
        *c = (U16)((*c & 0xFFF) ? (*c & 0xF000) | s_place[*c & 0xFFF] : 0);
        s_stage->layers[i].tiles = (U16)(s_stage->layers[i].tiles + (*c != 0));
    }
    s_stage->header.bigTiles = (U16)big;
    s_stage->header.smallTiles = (U16)(n - big);
    for (i = 0; i < s_paletteCount; i++) list[i] = (Item){ (U32)i, s_palettes[i], 512 };
    paletteList = pack(list, s_paletteCount, &paletteSize);
    sprites = all_sprites(lists, listCount, &spriteSize);
    stage_view(s_stage, &view);
    {
        U32 maps = file_size(view.tilemaps), kinds = 8 + (U32)(s_stage->kindsW * s_stage->kindsH);
        Item tile[] = { { 100, view.header, 36 }, { 300, px, (U32)(to - px) }, { 301, palettes, (U32)n }, { 302, flags, (U32)n },
                        { 400, paletteList, paletteSize }, { 401, s_motion, sizeof(s_motion) } };
        Item map[] = { { 100, view.header, 36 }, { 200, view.tilemaps, maps }, { 201, view.layers, 92 * (U32)s_stage->layerCount },
                       { 302, flags, (U32)n }, { 401, s_motion, sizeof(s_motion) }, { 500, view.kinds, kinds },
                       { 501, view.objects, 24 * (U32)s_stage->objectCount }, { 502, view.zones, 16 * (U32)s_stage->zoneCount }, { 600, sprites, spriteSize } };
        s_tileFile = pack(tile, 6, &s_tileFileSize);
        s_mapFile = pack(map, 9, &s_mapFileSize);
    }
    s_levelFileSize = file_size(base->stage->levelFile);
    s_stage->levelFile = file_copy(base->stage->levelFile, s_levelFileSize);
    free(px); free(palettes); free(flags); free(paletteList); free(sprites);
    #define FROM(file, number) (void *)stage_asset(file, number, 0)
    s_data = (OwnData){ FROM(s_mapFile, 100), FROM(s_mapFile, 200), FROM(s_mapFile, 201), FROM(s_mapFile, 500), FROM(s_mapFile, 501), FROM(s_mapFile, 502),
                          FROM(s_tileFile, 300), FROM(s_tileFile, 301), FROM(s_tileFile, 302), FROM(s_tileFile, 400), FROM(s_tileFile, 401), FROM(s_mapFile, 600) };
    #undef FROM
    free(s_tiles);
    s_tiles = 0;
}

/* Before anything else. The rest of the header is that of `base`. */
UNUSED void begin(const Source *base, const char *id, const char *name, int width, int height) {
    s_seed = 1970;
    s_tiles = calloc(MOST_TILES, sizeof(Tile));
    s_stage = calloc(1, sizeof(*s_stage));
    strcpy(s_stage->id, id);
    strcpy(s_stage->name, name);
    s_stage->stage = 1;
    s_stage->header = base->stage->header;
    s_stage->header.width = (short)width;
    s_stage->header.height = (short)height;
    s_stage->header.movingTiles = s_stage->header.paths = s_stage->header.bonusTarget = s_stage->header.secrets = 0;
}

/* For the level editor, and for a stage file. */
UNUSED Stage *open_made(void) {
    Stage *s;
    int i;
    s = stage_copy(s_stage);
    for (i = 0; i < s->objectCount; i++) s->from[i] = (short)i;
    s->tileFile = file_copy(s_tileFile, s_tileFileSize);
    s->mapFile = file_copy(s_mapFile, s_mapFileSize);
    s->levelFile = file_copy(s_stage->levelFile, s_levelFileSize);
    return s;
}
#endif
