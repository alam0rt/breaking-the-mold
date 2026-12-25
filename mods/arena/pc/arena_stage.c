/* =============================================================================
 * arena_stage.c  --  makes the arena, see arena.h
 * =============================================================================
 * First a list of tiles, taken from the disc or drawn here, and layers that refer to
 * it; at the end all of it in the form of a stage on the disc.
 *
 * The console's memory for tiles has 16 rows of 176 cells. A tile of 256 colours takes
 * two, one of 16 colours one, so what is drawn here has 15 shades and is dithered.
 * ========================================================================== */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "evil.h"
#include "port_runtime.h"
#include "stage.h"

typedef unsigned char U8;
typedef unsigned short U16;
typedef unsigned U32;

enum { WIDTH = 156, HEIGHT = 64, MOST_TILES = 2816, MOST_CELLS = 2790, MOST_PALETTES = 18, ONE = 0x10000 };
enum { SOLID, SEE_THROUGH };                /* tile flags */
enum { ADDED = 1 };                         /* StageLayer::kind: light on what is behind */

static U32 s_seed;
static int roll(int n) { s_seed = s_seed * 1103515245u + 12345u; return (int)((s_seed >> 16 & 0x7FFF) * (U32)n >> 15); }
static float limit(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

/* ---- tiles ---------------------------------------------------------------- */

typedef struct Tile { U8 px[256]; U8 small, palette, flags; } Tile;
static Tile *s_tiles;                       /* from 1; 0 = nothing there */
static int s_tileCount, s_cells;
static U16 s_palettes[MOST_PALETTES][256];
static U8 s_motion[MOST_PALETTES][4];
static int s_paletteCount;

static int add_tile(const U8 *px, int small, int palette, int flags) {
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

static int palette_from(Source *s, int n) {
    if (s->palette[n] < 0) {
        const U8 *p = stage_asset(s->stage->tileFile, 400, 0);
        U32 at;
        memcpy(&at, p + 4 + n * 12 + 8, 4);
        memcpy(s_palettes[s_paletteCount], p + at, 512);
        s->palette[n] = (signed char)s_paletteCount++;
    }
    return s->palette[n];
}
static int tile_from(Source *s, int n) {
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
static int cell_of(const Source *s, int layer, int x, int y) {
    const StageLayer *l = &s->stage->layers[layer];
    x -= l->l;
    y -= l->t;
    return x < 0 || y < 0 || x >= l->r || y >= l->b ? 0 : s->stage->cells[layer][y * l->r + x];
}
static void open_source(Source *s, const char *id, int stage) {
    StageLevel levels[32];
    int i, n = stage_levels(levels, 32);
    memset(s, 0, sizeof(*s));
    memset(s->palette, -1, sizeof(s->palette));
    for (i = 0; i < n; i++) if (!strcmp(levels[i].id, id)) s->stage = stage_open(i, stage);
}

/* ---- pictures that are drawn here ------------------------------------------ */

typedef struct Art { int w, h; float *v; U8 *there; } Art;      /* v: 0 to 1 */
static Art new_art(int w, int h) {
    Art a = { w, h, calloc((size_t)(w * h), sizeof(float)), calloc((size_t)(w * h), 1) };
    return a;
}
static void drop_art(Art *a) { free(a->v); free(a->there); }

/* In 15 shades. Where it is not `there`, or `dark` and next to nothing, one sees through it. */
static void art_tiles(const Art *a, int palette, int flags, int dark, U16 *to) {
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
static int ramp(const float (*c)[3], int n, int light) {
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
static float lattice(int x, int y, int w, int h, int salt) {
    U32 n = (U32)((x % w + w) % w) * 374761393u + (U32)((y % h + h) % h) * 668265263u + (U32)salt * 2246822519u;
    n = (n ^ n >> 13) * 1274126177u;
    return (float)((n ^ n >> 16) & 0xFFFF) / 65535.0f;
}
static float noise(float x, float y, int w, int h, int salt) {
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - (float)ix, fy = y - (float)iy, a, b;
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    a = lattice(ix, iy, w, h, salt) * (1 - fx) + lattice(ix + 1, iy, w, h, salt) * fx;
    b = lattice(ix, iy + 1, w, h, salt) * (1 - fx) + lattice(ix + 1, iy + 1, w, h, salt) * fx;
    return a * (1 - fy) + b * fy;
}
/* u, v: 0 to 1 over the whole picture. */
static float clouds(float u, float v, int w, int h, int salt) {
    float sum = 0, part = 0.5f;
    int i;
    for (i = 0; i < 6; i++, w *= 2, h *= 2, part /= 2) sum += part * noise(u * (float)w, v * (float)h, w, h, salt + i);
    return sum;
}

/* How light the wall of the Gate is there: the skin of the moons. */
static float wall_light(const Source *gate, int x, int y) {
    const Stage *g = gate->stage;
    const StageLayer *l = &g->layers[8];
    const U8 *px = stage_asset(g->tileFile, 300, 0), *palettes = stage_asset(g->tileFile, 301, 0), *list = stage_asset(g->tileFile, 400, 0);
    int n = cell_of(gate, 8, l->l + 20 + x / 16 % 40, l->t + 12 + y / 16 % 24) & 0xFFF, big = g->header.bigTiles, v;
    U32 at;
    if (!n) return 0.3f;
    x %= 16;
    y %= 16;
    if (n <= big) v = px[(n - 1) * 256 + y * 16 + x];
    else v = px[big * 256 + (n - 1 - big) * 128 + y * 8 + x / 2] >> (x & 1) * 4 & 15;
    memcpy(&at, list + 4 + palettes[n - 1] * 12 + 8, 4);
    memcpy(&v, list + at + v * 2, 2);
    v &= 0x7FFF;
    return (float)((v & 31) + (v >> 5 & 31) + (v >> 10 & 31)) / 93.0f;
}

/* A round moon with light from the upper right, and a ring around it if there is room. */
static void draw_moon(const Source *gate, Art *a, float cx, float cy, float r, int ring) {
    int x, y;
    for (y = 0; y < a->h; y++) for (x = 0; x < a->w; x++) {
        float dx = ((float)x + 0.5f - cx) / r, dy = ((float)y + 0.5f - cy) / r, d = dx * dx + dy * dy;
        float *v = &a->v[y * a->w + x];
        U8 *there = &a->there[y * a->w + x];
        if (d < 1) {
            float dz = sqrtf(1 - d), light = dx * 0.55f - dy * 0.5f + dz * 0.45f, skin, rim;
            /* The wall, bent round. */
            skin = wall_light(gate, (int)((atan2f(dx, dz) / 3.1416f + 0.5f) * r * 3.0f), (int)((asinf(limit(dy, -1, 1)) / 3.1416f + 0.5f) * r * 3.0f));
            rim = powf(1 - dz, 4) * limit(0.5f - light, 0, 1);
            *v = limit(light, 0, 1) * (0.25f + skin * 1.5f) + rim * 0.25f;
            *there = 1;
        }
        if (ring) {
            float ry = (dy - dx * 0.22f) * 4.6f, rd = sqrtf(dx * dx + ry * ry);
            if (rd > 1.32f && rd < 2.05f && (dy - dx * 0.22f > 0 || d >= 1)) {
                float band = 0.45f + 0.4f * noise(rd * 26, 0, 999, 9, 77) - (fabsf(rd - 1.78f) < 0.035f ? 0.5f : 0);
                float shadow = dx < -0.2f && dy - dx * 0.22f < 0 ? 0.35f : 1;
                if (band > 0.12f) {
                    *v = band * shadow * (0.75f + 0.12f * dx);
                    *there = 1;
                }
            }
        }
    }
}

/* The first frame of a sprite: how light each point is. */
static Art sprite_light(const Stage *s, U32 id) {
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
static float smooth_at(const Art *a, float x, float y) {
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

static int new_layer(int l, int t, int w, int h, int z, float scroll) {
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
static void repeats(int layer) { s_stage->layers[layer].repeatX = 1; s_stage->layers[layer].repeatY = 256; }
static void tint(int layer, int i, int r, int g, int b) {
    U8 *c = s_stage->layers[layer].colours[i];
    c[0] = (U8)r; c[1] = (U8)g; c[2] = (U8)b;
}
static void tint_all(int layer, int r, int g, int b) {
    int i;
    for (i = 0; i < 16; i++) {
        U8 *c = s_stage->layers[layer].colours[i];
        tint(layer, i, c[0] * r / 64, c[1] * g / 64, c[2] * b / 64);
    }
}
static void put(int layer, int x, int y, int cell) {
    const StageLayer *l = &s_stage->layers[layer];
    if (l->repeatX) {
        x = (x % l->r + l->r) % l->r;
        y = (y % l->b + l->b) % l->b;
    }
    if (cell & 0xFFF && x >= 0 && y >= 0 && x < l->r && y < l->b) s_stage->cells[layer][y * l->r + x] = (U16)cell;
}
static void put_art(int layer, int x, int y, const U16 *tiles, int w, int h) {
    int i, j;
    for (j = 0; j < h; j++) for (i = 0; i < w; i++) put(layer, x + i, y + j, tiles[j * w + i]);
}
typedef struct Piece { int from, x, y, w, h; } Piece;      /* of the Gate: layer 0 = 9 to 11 */
static void put_piece(Source *s, const Piece *p, int layer, int x, int y) {
    int i, j, k;
    for (k = p->from ? p->from : 9; k <= (p->from ? p->from : 11); k++) for (j = 0; j < p->h; j++) for (i = 0; i < p->w; i++) {
        int cell = cell_of(s, k, p->x + i, p->y + j);
        put(layer, x + i, y + j, tile_from(s, cell & 0xFFF) | (cell & 0xF000));
    }
}
/* With the ground to walk on. */
static void place(Source *s, const Piece *p, int layer, int x, int y) {
    int i, j;
    put_piece(s, p, layer, x, y);
    for (j = 0; j < p->h; j++) for (i = 0; i < p->w; i++) {
        int kind = stage_kind_at(s->stage, p->x + i, p->y + j);
        if (kind) stage_set_kind(s_stage, x + i, y + j, kind);
    }
}
static void thing(int type, int layer, int x, int y) {
    StageObject *o = &s_stage->objects[s_stage->objectCount++];
    int side = type == 10 && layer == 2 ? 40 : 8;
    memset(o, 0, sizeof(*o));
    o->x = (short)x; o->y = (short)y;
    o->l = (short)(x - side); o->r = (short)(x + side); o->t = (short)(y - side); o->b = (short)(y + side);
    o->type = (U16)type;
    o->layer = (U8)layer;
}
/* Clayballs in a bow; column, row: its ends. */
static void bow(int column, int row, int n, int high) {
    int i;
    for (i = 0; i < n; i++) {
        float t = n > 1 ? (float)i / (float)(n - 1) * 2 - 1 : 0;
        thing(2, 2, column * 16 + i * 24, row * 16 - (int)((float)high * (1 - t * t)));
    }
}

/* ---- the sky ---------------------------------------------------------------- */

static void make_stars(void) {
    enum { DOTS = 14, SPARKS = 6, GLINTS = 3 };
    static const U8 k_tints[4][3] = { { 128, 128, 128 }, { 90, 110, 150 }, { 150, 110, 90 }, { 150, 90, 140 } };
    static const U8 k_twinkle[12] = { 31, 31, 30, 27, 20, 12, 9, 14, 22, 28, 31, 31 };
    int palette = s_paletteCount++, i, k, layer, tiles[DOTS + SPARKS + GLINTS], n = 0;
    U16 *c = s_palettes[palette];
    /* 1 to 12 go round; 13 to 15 stay: the rays. */
    for (i = 0; i < 12; i++) c[1 + i] = (U16)(k_twinkle[i] * 0x421);
    c[13] = 11 * 0x421; c[14] = 6 * 0x421; c[15] = 18 * 0x421;
    for (i = 1; i < 16; i++) c[i] |= 0x8000;            /* light: a dim star is no dark spot on a cloud */
    s_motion[palette][0] = 1; s_motion[palette][1] = 1; s_motion[palette][2] = 12; s_motion[palette][3] = 5;
    for (i = 0; i < DOTS + SPARKS + GLINTS; i++) {
        U8 px[128] = { 0 };
        #define DOT(x, y, v) px[(y) * 8 + (x) / 2] = (U8)((px[(y) * 8 + (x) / 2] & (0xF0 >> ((x) & 1) * 4)) | (v) << ((x) & 1) * 4)
        if (i < DOTS) {
            for (k = 1 + roll(3); k; k--) { int x = roll(16), y = roll(16), v = roll(3) ? 13 + roll(2) : 1 + roll(12); DOT(x, y, v); }
        } else if (i < DOTS + SPARKS) {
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
    for (layer = 0; layer < 3; layer++) {
        static const struct { int w, h, z, first, count, one_in; float scroll; } k[3] = {
            { 48, 34, 60, 0, DOTS, 3, 0.03f }, { 44, 38, 130, DOTS - 5, SPARKS + 5, 13, 0.09f }, { 56, 42, 180, DOTS + 3, SPARKS - 3 + GLINTS, 90, 0.2f },
        };
        int at = new_layer(0, 0, k[layer].w, k[layer].h, k[layer].z, k[layer].scroll);
        repeats(at);
        s_stage->layers[at].kind = ADDED;
        for (i = 0; i < 4; i++) tint(at, i, k_tints[i][0], k_tints[i][1], k_tints[i][2]);
        for (i = 0; i < k[layer].w * k[layer].h; i++) if (!roll(k[layer].one_in)) {
            put(at, i % k[layer].w, i / k[layer].w, tiles[k[layer].first + roll(k[layer].count)] | (roll(3) ? 0 : 1 + roll(3)) << 12);
        }
        if (layer == 2) s_stage->layers[at].speedX = 1;
    }
}

/* One cloud, as light: seen twice, in two colours and at two distances. */
static void make_nebula(void) {
    enum { W = 32, H = 16 };
    static const float k_light[3][3] = { { 8, 8, 10 }, { 120, 116, 130 }, { 255, 250, 255 } };
    U16 tiles[W * H];
    Art a = new_art(W * 16, H * 16);
    int x, y, layer;
    for (y = 0; y < a.h; y++) for (x = 0; x < a.w; x++) {
        float u = (float)x / (float)a.w, v = (float)y / (float)a.h;
        float wu = u + 0.16f * (clouds(u, v, 4, 2, 40) - 0.5f), wv = v + 0.3f * (clouds(u, v, 4, 2, 60) - 0.5f);
        float body = clouds(wu, wv, 4, 2, 10), thread = 1 - fabsf(clouds(wu, wv, 6, 3, 90) * 2 - 1);
        a.v[y * a.w + x] = powf(limit((body - 0.53f) * 2.7f, 0, 1), 1.25f) * (0.4f + 0.75f * powf(thread, 5));
        a.there[y * a.w + x] = 1;
    }
    art_tiles(&a, ramp(k_light, 3, 1), SEE_THROUGH, 1, tiles);
    drop_art(&a);
    for (layer = 0; layer < 2; layer++) {
        int at = new_layer(0, 0, W, H, layer ? 100 : 80, layer ? 0.07f : 0.045f);
        repeats(at);
        put_art(at, layer ? 13 : 0, layer ? 9 : 0, tiles, W, H);
        s_stage->layers[at].kind = ADDED;
        if (layer) tint_all(at, 9, 24, 36);
        else tint_all(at, 40, 16, 50);
    }
}

/* Universe Enema's burst, so large that it is a nebula. */
static void make_burst(const Source *lamp) {
    enum { SIZE = 14 };
    static const float k_glow[4][3] = { { 10, 0, 12 }, { 96, 12, 84 }, { 224, 84, 176 }, { 255, 236, 250 } };
    Art small = sprite_light(lamp->stage, 0x02A10C60), a;
    U16 tiles[SIZE * SIZE];
    int x, y, at;
    if (!small.v) return;
    a = new_art(SIZE * 16, SIZE * 16);
    for (y = 0; y < a.h; y++) for (x = 0; x < a.w; x++) {
        float u = (float)x / (float)a.w, v = (float)y / (float)a.h, dx = u - 0.5f, dy = v - 0.5f, d = sqrtf(dx * dx + dy * dy) * 2;
        float wu = u + 0.07f * (clouds(u, v, 5, 5, 120) - 0.5f), wv = v + 0.07f * (clouds(u, v, 5, 5, 140) - 0.5f);
        float light = smooth_at(&small, wu * (float)(small.w + 3) - 1.5f, wv * (float)(small.h + 3) - 1.5f);
        float dust = 0.45f + 1.1f * clouds(u, v, 6, 6, 160), halo = 0.5f * powf(limit(1 - d, 0, 1), 1.6f);
        /* The heart is not flat: threads of dust hang in front of it. */
        float thread = powf(1 - fabsf(clouds(wu, wv, 5, 5, 180) * 2 - 1), 4);
        a.v[y * a.w + x] = limit(light * light * (0.25f + 0.45f * dust) * (1 - 0.55f * thread) + halo * dust * 0.8f, 0, 1) * limit((1 - d) * 5, 0, 1);
        a.there[y * a.w + x] = 1;
    }
    art_tiles(&a, ramp(k_glow, 4, 1), SEE_THROUGH, 1, tiles);
    drop_art(&a);
    drop_art(&small);
    at = new_layer(0, 0, 60, 24, 110, 0.06f);
    put_art(at, 4, 1, tiles, SIZE, SIZE);
    s_stage->layers[at].kind = ADDED;
    tint_all(at, 28, 22, 36);
}

static void make_moons(const Source *gate) {
    static const float k_clay[5][3] = { { 14, 6, 26 }, { 70, 32, 62 }, { 160, 86, 76 }, { 226, 158, 116 }, { 255, 232, 196 } };
    static const float k_bone[3][3] = { { 10, 10, 28 }, { 88, 98, 132 }, { 224, 232, 250 } };
    U16 tiles[20 * 12];
    Art a = new_art(20 * 16, 11 * 16);
    int at = new_layer(0, 0, 60, 34, 150, 0.12f);
    draw_moon(gate, &a, 160, 88, 74, 1);
    art_tiles(&a, ramp(k_clay, 5, 0), SOLID, 0, tiles);
    put_art(at, 24, 9, tiles, 20, 11);
    drop_art(&a);
    tint_all(at, 84, 80, 88);
    a = new_art(4 * 16, 4 * 16);
    draw_moon(gate, &a, 32, 32, 29, 0);
    art_tiles(&a, ramp(k_bone, 3, 0), SOLID, 0, tiles);
    at = new_layer(0, 0, 60, 30, 170, 0.16f);
    put_art(at, 14, 13, tiles, 4, 4);
    drop_art(&a);
    tint_all(at, 70, 72, 84);
}

/* ---- lava lamps -------------------------------------------------------------- */

enum { GLASS_W = 8, GLASS_H = 11, LAMP_H = 21, LAMP_X = 48, LAMP_LAYER = 6, WAX = GLASS_W * GLASS_H, BLOBS = 6 };
ArenaLamp g_arenaLamps[ARENA_LAMPS] = {
    { 0, 0, ONE, 838, 90, 14, 40 }, { 0, 0, ONE, 838, 26, 84, 22 }, { 0, 0, 0, 618, 12, 20, 60 },
};
typedef struct Wax { int tile, column, row; U8 glass[256], px[128]; } Wax;
static Wax s_wax[ARENA_LAMPS][WAX];
static int s_waxCount[ARENA_LAMPS];
static float s_left[GLASS_H * 16], s_right[GLASS_H * 16];      /* the glass, of a lamp */

static void make_lamp(Source *lamp, int which, int column, int row, float scroll) {
    static const float k_wax[ARENA_LAMPS][3][3] = {
        { { 92, 4, 34 }, { 226, 24, 78 }, { 255, 150, 130 } },
        { { 10, 70, 30 }, { 60, 200, 60 }, { 226, 255, 130 } },
        { { 36, 16, 110 }, { 70, 90, 240 }, { 170, 236, 255 } },
    };
    static const U8 k_glass[ARENA_LAMPS][3] = { { 64, 64, 64 }, { 36, 72, 40 }, { 40, 44, 90 } };
    ArenaLamp *l = &g_arenaLamps[which];
    int palette = ramp(k_wax[which], 3, 0), wax, glass, x, y;
    int wide = scroll < 1 ? 110 : WIDTH, high = scroll < 1 ? 60 : HEIGHT;
    const Stage *s = lamp->stage;
    const U8 *px = stage_asset(s->tileFile, 300, 0), *flags = stage_asset(s->tileFile, 302, 0);
    l->x = column * 16;
    l->y = row * 16;
    l->scroll = (int)(scroll * ONE);
    wax = new_layer(0, 0, wide, high, l->z, scroll);
    glass = new_layer(0, 0, wide, high, l->z + 2, scroll);
    s_stage->layers[glass].kind = ADDED;
    tint_all(wax, 100, 100, 100);
    tint_all(glass, k_glass[which][0], k_glass[which][1], k_glass[which][2]);
    s_waxCount[which] = 0;
    for (y = 0; y < LAMP_H; y++) for (x = 0; x < GLASS_W; x++) {
        int n = cell_of(lamp, LAMP_LAYER, s->layers[LAMP_LAYER].l + LAMP_X + x, s->layers[LAMP_LAYER].t + y) & 0xFFF, at;
        if (!n) continue;
        put(glass, column + x, row + y, tile_from(lamp, n));
        if (y >= GLASS_H || n > s->header.bigTiles || !(flags[n - 1] & SEE_THROUGH)) continue;
        {
            Wax *w = &s_wax[which][s_waxCount[which]];
            memset(w->px, 0, sizeof(w->px));
            if (!(at = add_tile(w->px, 1, palette, SOLID))) continue;
            {   /* Not where the picture is black: that is the metal below. */
                const U8 *from = px + (n - 1) * 256;
                const U16 *colours = s_palettes[palette_from(lamp, stage_asset(s->tileFile, 301, 0)[n - 1])];
                int k;
                for (k = 0; k < 256; k++) {
                    int c = colours[from[k]];
                    w->glass[k] = (c & 31) + (c >> 5 & 31) + (c >> 10 & 31) > 9;
                }
            }
            w->tile = at;
            w->column = x;
            w->row = y;
            s_waxCount[which]++;
            put(wax, column + x, row + y, at);
        }
    }
}
int arena_wax_count(int lamp) { return s_waxCount[lamp]; }
const U8 *arena_wax(int lamp, int i, int *tile) {
    *tile = s_wax[lamp][i].tile;
    return s_wax[lamp][i].px;
}

/* Blobs rise while they are warm and sink when they have cooled. Where they are close, they
 * are one: a point is wax if all of them together are near enough. */
typedef struct Blob { float x, y, r, up, heat, sway; } Blob;
static Blob s_blobs[ARENA_LAMPS][BLOBS];

static void glass_sides(void) {
    int i, x, y;
    for (y = 0; y < GLASS_H * 16; y++) { s_left[y] = 999; s_right[y] = 0; }
    for (i = 0; i < s_waxCount[0]; i++) for (y = 0; y < 16; y++) for (x = 0; x < 16; x++) if (s_wax[0][i].glass[y * 16 + x]) {
        float at = (float)(s_wax[0][i].column * 16 + x);
        int row = s_wax[0][i].row * 16 + y;
        if (at < s_left[row]) s_left[row] = at;
        if (at > s_right[row]) s_right[row] = at;
    }
}
void arena_wax_step(int lamp) {
    enum { TOP = 40, FLOOR = GLASS_H * 16 - 10 };
    static int seed = 7;
    static float t;
    Blob *b = s_blobs[lamp];
    int i, k, x, y;
    t += 0.02f;
    if (s_right[100] <= s_left[100]) glass_sides();
    for (i = 0; i < BLOBS; i++) {
        float middle, room;
        if (!b[i].r) {
            seed = seed * 1103515245 + 12345;
            b[i].r = 7.0f + (float)(i * 5 % 9) + (float)(lamp * 3 % 4);
            b[i].y = TOP + (float)((unsigned)seed >> 16 & 127);
            b[i].heat = (float)((unsigned)seed >> 8 & 255) / 255;
            b[i].sway = (float)(i * 2 + lamp);
        }
        /* Warmed below, cooled above. */
        b[i].heat += (b[i].y > FLOOR - 26 ? 0.011f : b[i].y < TOP + 24 ? -0.009f : -0.0006f) * (12 / b[i].r);
        b[i].heat = limit(b[i].heat, 0, 1);
        b[i].up += ((b[i].heat > 0.5f ? -0.75f : 0.6f) - b[i].up) * 0.035f;
        b[i].y = limit(b[i].y + b[i].up, TOP, FLOOR);
        y = (int)limit(b[i].y, 0, GLASS_H * 16 - 1);
        middle = (s_left[y] + s_right[y]) / 2;
        room = (s_right[y] - s_left[y]) / 2 - b[i].r;
        b[i].x = middle + sinf(t * 0.6f + b[i].sway) * (room > 0 ? room * 0.75f : 0);
    }
    for (k = 0; k < s_waxCount[lamp]; k++) {
        Wax *w = &s_wax[lamp][k];
        memset(w->px, 0, sizeof(w->px));
        for (y = 0; y < 16; y++) {
            float py = (float)(w->row * 16 + y);
            /* A pool on the floor that the blobs come out of. */
            float pool = py - (FLOOR - 6);
            for (x = 0; x < 16; x++) {
                float px = (float)(w->column * 16 + x), sum = 0, down = 0, all = 0.0001f;
                int shade;
                if (!w->glass[y * 16 + x]) continue;
                for (i = 0; i < BLOBS; i++) {
                    float dx = px - b[i].x, dy = (py - b[i].y) * (b[i].up < 0 ? 0.88f : 0.94f), d = dx * dx + dy * dy + 1, f = b[i].r * b[i].r / d;
                    sum += f;
                    down += f * dy / sqrtf(d) * limit(d / (b[i].r * b[i].r), 0, 1);
                    all += f;
                }
                if (pool > -14) sum += 100 / ((pool - 14) * (pool - 14)), down += pool > 0 ? sum * 0.6f : 0;
                if (pool > 0) sum = 2;
                if (sum < 1) continue;
                /* The lamp is below: what faces down is bright. */
                shade = (int)(6.5f + 7.5f * limit(down / all, -1, 1) + (py / (GLASS_H * 16) - 0.5f) * 5 + (float)((x ^ y) & 1) * 0.5f);
                shade = shade < 1 ? 1 : shade > 15 ? 15 : shade;
                w->px[y * 8 + x / 2] |= (U8)(shade << (x & 1) * 4);
            }
        }
    }
}

/* What the lamps shed on what is behind them: one glow, in the colour of each. */
static void make_glow(void) {
    enum { SIZE = 16 };
    static const float k_light[2][3] = { { 6, 6, 6 }, { 200, 200, 200 } };
    U16 tiles[SIZE * SIZE];
    Art a = new_art(SIZE * 16, SIZE * 16);
    int x, y, i, near = new_layer(0, 0, WIDTH, HEIGHT, 836, 1), far = new_layer(0, 0, 110, 60, 616, 0.65f);
    for (y = 0; y < a.h; y++) for (x = 0; x < a.w; x++) {
        float dx = (float)(x * 2 + 1) / (float)a.w - 1, dy = (float)(y * 2 + 1) / (float)a.h - 1, d = sqrtf(dx * dx + dy * dy);
        a.v[y * a.w + x] = d < 1 ? (1 - d) * (1 - d) * 0.95f : 0;
        a.there[y * a.w + x] = d < 1;
    }
    art_tiles(&a, ramp(k_light, 2, 1), SEE_THROUGH, 1, tiles);
    drop_art(&a);
    s_stage->layers[near].kind = s_stage->layers[far].kind = ADDED;
    for (i = 0; i < ARENA_LAMPS; i++) {
        const ArenaLamp *l = &g_arenaLamps[i];
        int at = l->scroll == ONE ? near : far, k;
        tint(at, i, l->r, l->g, l->b);
        for (k = 0; k < SIZE * SIZE; k++) if (tiles[k]) put(at, l->x / 16 + 4 - SIZE / 2 + k % SIZE, l->y / 16 + 7 - SIZE / 2 + k / SIZE, tiles[k] | i << 12);
    }
}

/* ---- stones ------------------------------------------------------------------- */

static const Piece k_floor = { 0, 281, 41, 54, 4 }, k_stack = { 0, 281, 28, 8, 13 }, k_henge = { 0, 306, 26, 30, 15 };
static const Piece k_lintel12 = { 0, 214, 26, 12, 3 }, k_lintel16 = { 0, 350, 31, 16, 3 }, k_lintel18 = { 0, 367, 25, 18, 3 },
                   k_lintel10 = { 0, 127, 30, 10, 3 };
/* The statues, from the smallest. */
static const Piece k_statues[5] = { { 5, 4, 15, 4, 6 }, { 4, 18, 16, 5, 6 }, { 3, 34, 16, 7, 8 }, { 6, 52, 17, 9, 9 }, { 7, 71, 17, 11, 12 } };

static void make_statues(Source *gate) {
    /* column, row of each, at its own depth */
    static const struct { int w, h, z; float scroll; U8 tint[3]; signed char at[4][2]; } k[4] = {
        { 70, 34, 200, 0.29f, { 44, 40, 76 }, { { 25, 26 }, { 58, 20 }, { 0, 0 }, { 0, 0 } } },
        { 80, 38, 300, 0.36f, { 52, 46, 82 }, { { 12, 27 }, { 70, 18 }, { 0, 0 }, { 0, 0 } } },
        { 94, 44, 400, 0.47f, { 60, 52, 84 }, { { 48, 35 }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
        { 116, 52, 500, 0.61f, { 68, 60, 86 }, { { 88, 38 }, { 0, 0 }, { 0, 0 }, { 0, 0 } } },
    };
    int i, j;
    for (i = 0; i < 4; i++) {
        int at = new_layer(0, 0, k[i].w, k[i].h, k[i].z, k[i].scroll);
        for (j = 0; j < 4; j++) if (k[i].at[j][0]) put_piece(gate, &k_statues[i], at, k[i].at[j][0], k[i].at[j][1]);
        tint_all(at, k[i].tint[0], k[i].tint[1], k[i].tint[2]);
    }
}

static void make_stones(Source *gate) {
    int back = new_layer(0, 0, WIDTH, HEIGHT, 850, 1), front, i;
    static const struct { const Piece *piece; int x, y; } k_steps[] = {
        /* the way up over the middle, and round the lamps */
        { &k_lintel10, 38, 45 }, { &k_lintel10, 109, 43 }, { &k_lintel10, 67, 41 }, { &k_lintel12, 58, 37 }, { &k_lintel10, 67, 33 },
        { &k_lintel16, 109, 27 }, { &k_lintel12, 129, 23 }, { &k_lintel10, 144, 28 }, { &k_lintel10, 145, 36 },
        { &k_lintel16, 40, 31 }, { &k_lintel12, 25, 27 }, { &k_lintel10, 12, 23 }, { &k_lintel10, 2, 30 }, { &k_lintel10, 1, 37 },
    };
    for (i = 0; i < 16; i++) memcpy(s_stage->layers[back].colours[i], gate->stage->layers[9].colours[i], 3);
    front = new_layer(0, 0, WIDTH, HEIGHT, 950, 1);
    for (i = 0; i < 16; i++) memcpy(s_stage->layers[front].colours[i], gate->stage->layers[9].colours[i], 3);
    place(gate, &k_floor, back, 51, 45);
    place(gate, &k_stack, back, 51, 32);
    place(gate, &k_henge, back, 76, 30);
    put_piece(gate, &k_statues[4], back, 88, 18);               /* on top of it */
    place(gate, &k_lintel18, front, 6, 44);
    place(gate, &k_lintel12, front, 23, 44);
    place(gate, &k_lintel18, front, 122, 42);
    place(gate, &k_lintel12, front, 139, 42);
    for (i = 0; i < (int)(sizeof(k_steps) / sizeof(k_steps[0])); i++) place(gate, k_steps[i].piece, front, k_steps[i].x, k_steps[i].y);
    /* A little violet from the sky in all of it. */
    tint_all(back, 60, 57, 84);
    tint_all(front, 64, 61, 86);
}

/* Broken stones that drift by, behind and in front. */
static void make_debris(Source *gate) {
    static const struct { int w, h, z, speed, n; float scroll; U8 tint[3]; } k[2] = {
        { 90, 46, 560, 1, 4, 0.72f, { 46, 40, 74 } }, { 120, 58, 1250, -6, 2, 1.3f, { 12, 9, 22 } },
    };
    static const Piece *const k_kinds[3] = { &k_lintel10, &k_lintel12, &k_lintel16 };
    int i, j;
    for (i = 0; i < 2; i++) {
        int at = new_layer(0, 0, k[i].w, k[i].h, k[i].z, k[i].scroll);
        repeats(at);
        for (j = 0; j < k[i].n; j++) {
            const Piece *p = k_kinds[roll(3)];
            put_piece(gate, p, at, j * k[i].w / k[i].n + roll(4), (j * 17 + 5) % (k[i].h - 4));
        }
        s_stage->layers[at].speedX = (short)k[i].speed;
        tint_all(at, k[i].tint[0], k[i].tint[1], k[i].tint[2]);
    }
}

static void make_things(void) {
    s_stage->header.startX = 56;
    s_stage->header.startY = 45;
    thing(10, 2, 64 * 16, 46 * 16 - 32);                /* the flag */
    bow(68, 40, 5, 20); bow(59, 36, 6, 24); bow(69, 32, 4, 16); bow(39, 44, 5, 40); bow(105, 43, 6, 60);
    bow(10, 43, 5, 0); bow(125, 41, 5, 0); bow(111, 26, 8, 30); bow(131, 22, 5, 24); bow(42, 30, 7, 30);
    bow(27, 26, 5, 24); bow(14, 22, 4, 16); bow(3, 36, 4, 10); bow(146, 27, 4, 16); bow(80, 44, 12, 50); bow(78, 29, 5, 12);
    thing(48, 1, 98 * 16, 46 * 16 - 16);
    thing(50, 1, 86 * 16, 46 * 16 - 16);
    thing(49, 1, 30 * 16, 44 * 16 - 16);
    thing(45, 1, 146 * 16, 42 * 16 - 16);
    thing(50, 1, 118 * 16, 27 * 16 - 16);
    thing(48, 1, 48 * 16, 31 * 16 - 16);
    thing(103, 1, 72 * 16, 24 * 16); thing(103, 1, 20 * 16, 18 * 16); thing(103, 1, 134 * 16, 16 * 16);
    thing(12, 2, 103 * 16, 29 * 16);                    /* Universe Enema, beside the statue */
    thing(23, 2, 17 * 16, 21 * 16 + 8);                 /* 1970's */
    thing(24, 2, 6 * 16, 28 * 16 + 8);                  /* swirly Q */
    thing(8, 2, 135 * 16, 21 * 16);                     /* halo */
    thing(9, 2, 149 * 16, 34 * 16);                     /* a life */
    thing(3, 2, 150 * 16, 26 * 16 + 8); thing(3, 2, 72 * 16, 44 * 16); thing(3, 2, 6 * 16, 35 * 16 + 8);
}

/* ---- in the form of the disc ------------------------------------------------- */

typedef struct Item { U32 number; const void *data; U32 size; } Item;
static U8 *pack(const Item *items, int n, U32 *total) {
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
static U8 *all_sprites(const U8 *const *lists, int n, U32 *total) {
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
static ArenaData s_data;

static U8 *file_copy(const U8 *from, U32 size) {
    U8 *to = calloc(size + 2048, 1);
    memcpy(to, from, size);
    return to;
}
static U32 file_size(const U8 *file) {      /* of one from the disc */
    U32 n, i, end = 0, e[3];
    memcpy(&n, file, 4);
    for (i = 0; i < n && i < 64; i++) {
        memcpy(e, file + 4 + i * 12, 12);
        if (e[1] + e[2] > end) end = e[1] + e[2];
    }
    return end;
}

static void finish(const Source *gate, const Source *lamp) {
    static U16 place_of[MOST_TILES];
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
        place_of[i] = (U16)++n;
        big += !small;
    }
    for (i = 0; i < s_stage->layerCount; i++) for (k = 0; k < s_stage->layers[i].r * s_stage->layers[i].b; k++) {
        U16 *c = &s_stage->cells[i][k];
        *c = (U16)((*c & 0xFFF) ? (*c & 0xF000) | place_of[*c & 0xFFF] : 0);
        s_stage->layers[i].tiles = (U16)(s_stage->layers[i].tiles + (*c != 0));
    }
    for (i = 0; i < ARENA_LAMPS; i++) for (k = 0; k < s_waxCount[i]; k++) s_wax[i][k].tile = place_of[s_wax[i][k].tile];
    s_stage->header.bigTiles = (U16)big;
    s_stage->header.smallTiles = (U16)(n - big);
    for (i = 0; i < s_paletteCount; i++) list[i] = (Item){ (U32)i, s_palettes[i], 512 };
    paletteList = pack(list, s_paletteCount, &paletteSize);
    {
        const U8 *lists[4] = { stage_asset(gate->stage->mapFile, 600, 0), stage_asset(lamp->stage->levelFile, 600, 0), stage_asset(lamp->stage->mapFile, 600, 0),
                               stage_asset(gate->stage->levelFile, 600, 0) };
        sprites = all_sprites(lists, 4, &spriteSize);
    }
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
    s_levelFileSize = file_size(gate->stage->levelFile);
    s_stage->levelFile = file_copy(gate->stage->levelFile, s_levelFileSize);
    free(px); free(palettes); free(flags); free(paletteList); free(sprites);
    #define FROM(file, number) (void *)stage_asset(file, number, 0)
    s_data = (ArenaData){ FROM(s_mapFile, 100), FROM(s_mapFile, 200), FROM(s_mapFile, 201), FROM(s_mapFile, 500), FROM(s_mapFile, 501), FROM(s_mapFile, 502),
                          FROM(s_tileFile, 300), FROM(s_tileFile, 301), FROM(s_tileFile, 302), FROM(s_tileFile, 400), FROM(s_tileFile, 401), FROM(s_mapFile, 600) };
}

static int make(void) {
    static int tried;
    static Source gate, lamp;
    if (tried) return s_mapFile != 0;
    tried = 1;
    open_source(&gate, "PHRO", 1);
    open_source(&lamp, "SEVN", 1);
    if (gate.stage && lamp.stage && gate.stage->layerCount > 12 && lamp.stage->layerCount > LAMP_LAYER) {
        s_seed = 1970;
        s_tiles = calloc(MOST_TILES, sizeof(Tile));
        s_stage = calloc(1, sizeof(*s_stage));
        strcpy(s_stage->id, "ARNA");
        strcpy(s_stage->name, "Space Arena");
        s_stage->stage = 1;
        s_stage->header = gate.stage->header;
        s_stage->header.width = WIDTH;
        s_stage->header.height = HEIGHT;
        s_stage->header.movingTiles = s_stage->header.paths = s_stage->header.bonusTarget = s_stage->header.secrets = 0;
        s_stage->header.back[0] = 7; s_stage->header.back[1] = 4; s_stage->header.back[2] = 18;
        /* What has to be there comes first, in case the memory for tiles is not enough. */
        make_stones(&gate);
        /* Their feet hang below the floor, so that the glass is where he is. */
        make_lamp(&lamp, 0, 21, 31, 1);
        make_lamp(&lamp, 1, 135, 29, 1);
        make_lamp(&lamp, 2, 41, 23, 0.65f);
        make_glow();
        make_statues(&gate);
        make_debris(&gate);
        make_stars();
        make_moons(&gate);
        make_burst(&lamp);
        make_nebula();
        make_things();
        port_log("arena: %d tiles in %d of %d cells, %d palettes, %d layers", s_tileCount, s_cells, MOST_CELLS, s_paletteCount, s_stage->layerCount);
        finish(&gate, &lamp);
        free(s_tiles);
    }
    stage_close(gate.stage);
    stage_close(lamp.stage);
    return s_mapFile != 0;
}

const ArenaData *arena_data(void) { return make() ? &s_data : 0; }

/* For the level editor, and for a stage file. */
static Stage *open_arena(void) {
    Stage *s;
    int i;
    if (!make()) return 0;
    s = stage_copy(s_stage);
    for (i = 0; i < s->objectCount; i++) s->from[i] = (short)i;
    s->tileFile = file_copy(s_tileFile, s_tileFileSize);
    s->mapFile = file_copy(s_mapFile, s_mapFileSize);
    s->levelFile = file_copy(s_stage->levelFile, s_levelFileSize);
    return s;
}
__attribute__((constructor)) static void known(void) {
    static const StageLevel k_level = { "ARNA", "Space Arena", ARENA_LEVEL, 1 };
    stage_add(&k_level, open_arena);
}
