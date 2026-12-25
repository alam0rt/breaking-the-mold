/* =============================================================================
 * arena_stage.c  --  makes the arena, see arena.h
 * =============================================================================
 * With the tools of the level editor's stage_make.h.
 * ========================================================================== */
#define MAKE_GROUND 9
#define MAKE_GROUND_END 11
#include "stage_make.h"
#include "arena.h"
#include "port_runtime.h"

enum { WIDTH = 156, HEIGHT = 64 };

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

/* ---- the sky ---------------------------------------------------------------- */

static void make_stars(void) {
    static const U8 k_tints[4][3] = { { 128, 128, 128 }, { 90, 110, 150 }, { 150, 110, 90 }, { 150, 90, 140 } };
    int tiles[STARS], i, layer;
    star_tiles(tiles);
    for (layer = 0; layer < 3; layer++) {
        static const struct { int w, h, z, first, count, one_in; float scroll; } k[3] = {
            { 48, 34, 60, 0, STAR_DOTS, 3, 0.03f }, { 44, 38, 130, STAR_DOTS - 5, STAR_SPARKS + 5, 13, 0.09f }, { 56, 42, 180, STAR_DOTS + 3, STAR_SPARKS - 3 + STAR_GLINTS, 90, 0.2f },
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

static int make(void) {
    static int tried;
    static Source gate, lamp;
    int i, k;
    if (tried) return s_mapFile != 0;
    tried = 1;
    open_source(&gate, "PHRO", 1);
    open_source(&lamp, "SEVN", 1);
    if (gate.stage && lamp.stage && gate.stage->layerCount > 12 && lamp.stage->layerCount > LAMP_LAYER) {
        begin(&gate, "ARNA", "Space Arena", WIDTH, HEIGHT);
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
        {
            const U8 *lists[4] = { stage_asset(gate.stage->mapFile, 600, 0), stage_asset(lamp.stage->levelFile, 600, 0), stage_asset(lamp.stage->mapFile, 600, 0),
                                   stage_asset(gate.stage->levelFile, 600, 0) };
            finish(&gate, lists, 4);
        }
        for (i = 0; i < ARENA_LAMPS; i++) for (k = 0; k < s_waxCount[i]; k++) s_wax[i][k].tile = s_place[s_wax[i][k].tile];
    }
    stage_close(gate.stage);
    stage_close(lamp.stage);
    return s_mapFile != 0;
}

static const OwnData *arena_data(void) { return make() ? &s_data : 0; }
static Stage *open_arena(void) { return make() ? open_made() : 0; }
__attribute__((constructor)) static void known(void) {
    static const OwnStage k_arena = { ARENA_LEVEL, 1, "ARNA", "Space Arena", 17, 1, arena_data, open_arena, arena_begun };
    own_stage_add(&k_arena);
}
