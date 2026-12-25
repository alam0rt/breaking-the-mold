/* =============================================================================
 * atmosphere_stage.c  --  makes the map of FREE FALL, see atmosphere.h
 * =============================================================================
 * Everything far away is on layers that move by less than the camera does. So where on its
 * layer a thing has to be depends on when he is to pass it: row_when().
 * ========================================================================== */
#define MAKE_GROUND 5                       /* YNT Weeds */
#define MAKE_GROUND_END 5
#include "stage_make.h"
#include "atmosphere.h"
#include "port_runtime.h"

enum { WIDTH = FALL_WIDTH, HEIGHT = FALL_HEIGHT, DOWN = HEIGHT * 16 - 240 };

/* The row that is in the middle of the picture when the camera is at y. */
static int row_when(int y, float scroll) { return (int)(((float)y * scroll + 120) / 16); }
static int rows_of(float scroll) { return (int)((DOWN * scroll + 240) / 16) + 6; }
/* One that goes round from left to right, but not up and down. */
static int wide_layer(int top, int w, int h, int z, float scroll) {
    int at = new_layer(0, top, w, h, z, scroll);
    s_stage->layers[at].repeatY = 257;
    return at;
}

/* ---- the sky: black, the blue edge of the air, a night over land ---- */

static void make_sky(void) {
    static const float k_space[4][3] = { { 2, 2, 8 }, { 2, 3, 14 }, { 4, 8, 32 }, { 8, 20, 66 } };
    static const float k_edge[4][3] = { { 8, 20, 66 }, { 26, 78, 144 }, { 22, 66, 122 }, { 12, 40, 80 } };
    static const float k_night[4][3] = { { 12, 40, 80 }, { 5, 20, 40 }, { 6, 26, 42 }, { 18, 62, 74 } };
    static const float SCROLL = 0.125f;
    const float (*const k[3])[3] = { k_space, k_edge, k_night };
    int rows = rows_of(SCROLL), ends[4], part, at = wide_layer(0, 32, rows, 40, SCROLL);
    ends[0] = 0;
    ends[1] = row_when(AIR_BEGINS, SCROLL) + 4;
    ends[2] = row_when(CLOUDS + 300, SCROLL) + 4;
    ends[3] = rows;
    for (part = 0; part < 3; part++) {
        int high = ends[part + 1] - ends[part], x, y;
        U16 tiles[128];
        Art a = new_art(16, high * 16);
        for (y = 0; y < a.h; y++) for (x = 0; x < 16; x++) {
            a.v[y * 16 + x] = ((float)y + 0.5f) / (float)a.h;
            a.there[y * 16 + x] = 1;
        }
        art_tiles(&a, ramp(k[part], 4, 0), SOLID, 0, tiles);
        for (y = 0; y < high; y++) for (x = 0; x < 32; x++) put(at, x, ends[part] + y, tiles[y]);
        drop_art(&a);
    }
}

/* Fewer and fewer where the air begins. */
static void make_stars(void) {
    static const U8 k_tints[4][3] = { { 128, 128, 128 }, { 90, 110, 150 }, { 150, 110, 90 }, { 70, 70, 80 } };
    static const struct { int w, z, first, count, one_in; float scroll; } k[3] = {
        { 48, 60, 0, STAR_DOTS, 3, 0.02f }, { 44, 70, STAR_DOTS - 5, STAR_SPARKS + 5, 13, 0.035f }, { 56, 80, STAR_DOTS + 3, STAR_SPARKS - 3 + STAR_GLINTS, 90, 0.05f },
    };
    int tiles[STARS], i, layer;
    star_tiles(tiles);
    for (layer = 0; layer < 3; layer++) {
        int rows = rows_of(k[layer].scroll), at = wide_layer(0, k[layer].w, rows, k[layer].z, k[layer].scroll);
        s_stage->layers[at].kind = ADDED;
        for (i = 0; i < 4; i++) tint(at, i, k_tints[i][0], k_tints[i][1], k_tints[i][2]);
        for (i = 0; i < k[layer].w * rows; i++) {
            float down = (float)(i / k[layer].w * 16 - 120) / k[layer].scroll, thin = limit((CLOUDS - down) / (CLOUDS - AIR_BEGINS), 0.12f, 1);
            if (roll(k[layer].one_in) || (float)roll(1000) > thin * 1000) continue;
            put(at, i % k[layer].w, i / k[layer].w, tiles[k[layer].first + roll(k[layer].count)] | (thin < 0.5f ? 3 : roll(3) ? 0 : 1 + roll(2)) << 12);
        }
    }
}

/* Soar Head's moon. The disc only has what is seen there, so its lower part is the upper part
 * turned round; that lies in the shadow. */
static void make_moon(const Source *soar) {
    enum { SIZE = 18, SHADES = 64 };
    static const float k_moon[4][3] = { { 5, 6, 16 }, { 84, 78, 88 }, { 196, 180, 160 }, { 255, 246, 226 } };
    static const float R = 134, CX = 143, CY = 150;
    int palette = s_paletteCount++, i, k, x, y, tx, ty, at = new_layer(0, 0, 120, rows_of(0.045f), 90, 0.045f);     /* a wide view shows a layer again beside itself */
    for (i = 0; i < SHADES; i++) {
        float p = (float)i / (SHADES - 1) * 3;
        int a = p >= 3 ? 2 : (int)p, v[3];
        for (k = 0; k < 3; k++) v[k] = (int)((k_moon[a][k] + (k_moon[a + 1][k] - k_moon[a][k]) * (p - (float)a)) / 8.0f);
        s_palettes[palette][i + 1] = (U16)(v[0] | v[1] << 5 | v[2] << 10);
    }
    for (ty = 0; ty < SIZE; ty++) for (tx = 0; tx < SIZE; tx++) {
        U8 px[256] = { 0 };
        int any = 0;
        for (y = 0; y < 16; y++) for (x = 0; x < 16; x++) {
            float dx = (float)(tx * 16 + x) + 0.5f - SIZE * 8, dy = (float)(ty * 16 + y) + 0.5f - SIZE * 8, d = sqrtf(dx * dx + dy * dy) / R;
            float part = limit((dy - 22) / 30, 0, 1), up, down, v, sun;
            if (d >= 1) continue;
            up = light_at(soar, 2, (int)(CX + dx), (int)(CY + dy));
            down = light_at(soar, 2, (int)(CX - dx), (int)(CY - dy));
            if (up < 0) up = down;
            if (down < 0) down = up;
            if (up < 0) up = down = 0.6f;
            v = up * (1 - part) + down * part;
            sun = limit(0.62f - (dy * 0.75f + dx * 0.45f) / R * 0.95f, 0.03f, 1);
            v = limit(powf(v, 1.35f) * sun * 1.1f, 0, 1) * (SHADES - 1) + (float)((x ^ y) & 1) * 0.5f;
            px[y * 16 + x] = (U8)(1 + (int)limit(v, 0, SHADES - 1));
            any = 1;
        }
        if (any) put(at, 2 + tx, ty, add_tile(px, 0, palette, SOLID));
    }
    tint_all(at, 74, 72, 74);
}

/* ---- the clouds, from Monk Rushmore ---- */

/* The same tile upside down: a bank of clouds has no lower side there. */
static int upside_down(Source *s, int n) {
    static U16 made[4096];
    const Stage *g = s->stage;
    int big = g->header.bigTiles, y;
    U8 px[256];
    if (n < 1 || n > big) return 0;
    if (!made[n]) {
        const U8 *from = stage_asset(g->tileFile, 300, 0) + (n - 1) * 256, *palettes = stage_asset(g->tileFile, 301, 0), *flags = stage_asset(g->tileFile, 302, 0);
        for (y = 0; y < 16; y++) memcpy(px + y * 16, from + (15 - y) * 16, 16);
        made[n] = (U16)add_tile(px, 0, palette_from(s, palettes[n - 1]), flags[n - 1] & SEE_THROUGH);
    }
    return made[n];
}
static void bank(Source *clouds, int from, int layer, int row, int shift, int under) {
    const StageLayer *f = &clouds->stage->layers[from], *l = &s_stage->layers[layer];
    int x, y;
    for (y = 0; y < f->b * (under ? 2 : 1); y++) for (x = 0; x < l->r; x++) {
        int down = y < f->b ? y : f->b * 2 - 1 - y, n = cell_of(clouds, from, f->l + (x + shift) % f->r, f->t + down) & 0xFFF;
        int cell = y < f->b ? tile_from(clouds, n) : upside_down(clouds, n);
        int at = (row + y - l->t) * l->r + x;
        if (cell && at >= 0 && at < l->r * l->b && !s_stage->cells[layer][at]) s_stage->cells[layer][at] = (U16)(cell | (under ? y * 16 / (f->b * 2) : 0) << 12);
    }
}
static void make_clouds(Source *clouds) {
    static const struct { int z, lower, speed; float scroll; U8 top[3], under[3]; } k[6] = {
        { 200, 0, 0, 0.25f, { 22, 34, 62 }, { 12, 20, 40 } }, { 300, -4, -1, 0.4f, { 34, 48, 78 }, { 16, 25, 46 } },
        { 310, 2, -1, 0.42f, { 38, 52, 82 }, { 17, 26, 48 } }, { 400, -3, -1, 0.6f, { 48, 62, 92 }, { 20, 30, 52 } },
        { 410, 4, -2, 0.63f, { 52, 66, 96 }, { 22, 32, 54 } }, { 700, 0, -2, 0.85f, { 62, 76, 104 }, { 24, 35, 58 } },
    };
    int i, j, c;
    for (i = 0; i < 6; i++) {
        int row = row_when(CLOUDS, k[i].scroll) - 6 + k[i].lower, at = wide_layer(row, 32, 12, k[i].z, k[i].scroll);
        bank(clouds, 3, at, row, i * 5, 1);
        for (j = 0; j < 16; j++) for (c = 0; c < 3; c++) {      /* darker and darker towards the lower side */
            s_stage->layers[at].colours[j][c] = (U8)(k[i].top[c] + (k[i].under[c] - k[i].top[c]) * j / 15);
        }
        s_stage->layers[at].speedX = (short)k[i].speed;
    }
    /* Mist, in front of him too. */
    for (i = 0; i < 2; i++) {
        float scroll = i ? 1.5f : 0.5f;
        int row = row_when(i ? CLOUDS : CLOUDS - 700, scroll), at = wide_layer(row - 15, 21, 32, i ? 1250 : 350, scroll);
        for (j = 0; j < (i ? 3 : 1); j++) bank(clouds, 9, at, row - 15 + j * 10, j * 8, 1);
        s_stage->layers[at].kind = ADDED;
        tint_all(at, i ? 26 : 10, i ? 34 : 15, i ? 50 : 26);
        s_stage->layers[at].speedX = (short)(i ? -6 : -2);
    }
}

/* The air that rushes past: thin lines, which only move because he does. */
static void make_streaks(void) {
    enum { KINDS = 4, LONG = 5, ROUND = 40 };
    static const float SCROLL = 1.7f, k_light[2][3] = { { 8, 10, 14 }, { 200, 220, 250 } };
    int first = row_when(AIR_BEGINS + 200, SCROLL), last = row_when(AIR_CALM + 500, SCROLL), high = last - first, x, y, i, j;
    int at = wide_layer(first, ROUND, high, 1240, SCROLL);
    U16 tiles[KINDS * LONG];
    Art a = new_art(KINDS * 16, LONG * 16);
    for (i = 0; i < KINDS; i++) for (x = i * 16 + 3 + i * 3, y = 0; y < a.h - i * 14; y++) {
        a.v[y * a.w + x] = sinf((float)y / (float)(a.h - i * 14) * 3.1416f) * (0.4f + 0.2f * (float)i);
        a.there[y * a.w + x] = 1;
    }
    art_tiles(&a, ramp(k_light, 2, 1), SEE_THROUGH, 1, tiles);
    drop_art(&a);
    s_stage->layers[at].kind = ADDED;
    for (i = 0; i < 16; i++) tint(at, i, 4 + i * 3, 4 + i * 3, 5 + i * 3);
    for (i = 0; i < high * ROUND / 45; i++) {
        int kind = roll(KINDS), end;
        x = roll(ROUND);
        y = roll(high - LONG);
        end = (y < high - y ? y : high - y) / 5;
        for (j = 0; j < LONG; j++) if (tiles[j * KINDS + kind]) put(at, x, y + j, tiles[j * KINDS + kind] | (end > 15 ? 15 : end) << 12);
    }
}

/* ---- YNT at night ---- */

/* The colour number of a point of a layer, for a layer with one palette of 256 colours. */
static int point_of(const Source *s, int layer, int x, int y) {
    const StageLayer *l = &s->stage->layers[layer];
    int n = cell_of(s, layer, l->l + x / 16, l->t + y / 16) & 0xFFF;
    if (x < 0 || y < 0 || n < 1 || n > s->stage->header.bigTiles) return -1;
    return stage_asset(s->stage->tileFile, 300, 0)[(n - 1) * 256 + y % 16 * 16 + x % 16];
}
/* On the disc the highest tower goes on above the picture. Here one sees its top, which is made of
 * what is below, upside down and narrower and narrower. */
static void add_top(Source *s, int layer, int at, int above) {
    int left = -1, right = 0, x, y, tx, ty, high = above * 16 - 4, palette, n = 0;
    const StageLayer *l = &s->stage->layers[layer];
    for (x = 0; x < l->r * 16; x++) if (light_at(s, layer, x, 0) >= 0) { if (left < 0) left = x; right = x; }
    for (x = left / 16; left >= 0 && !n; x++) n = cell_of(s, layer, l->l + x, l->t) & 0xFFF;
    if (left < 0 || right - left > 120) return;
    palette = palette_from(s, stage_asset(s->stage->tileFile, 301, 0)[n - 1]);
    for (ty = 0; ty < above; ty++) for (tx = left / 16; tx <= right / 16; tx++) {
        U8 px[256] = { 0 };
        int any = 0;
        for (y = 0; y < 16; y++) for (x = 0; x < 16; x++) {
            float up = (float)(above * 16 - 1 - (ty * 16 + y)) / (float)high, middle = (float)(left + right) / 2 + up * 5;
            float narrow = up < 1 ? sqrtf(1 - up * up) : 0, off = (float)(tx * 16 + x) - middle;
            int from, colour;
            if (narrow <= 0 || fabsf(off) > narrow * (float)(right - left) / 2) continue;
            from = (int)((float)(left + right) / 2 + off / narrow);
            colour = point_of(s, layer, from, (int)(up * (float)high * 0.8f));
            if (colour < 0) continue;
            px[y * 16 + x] = (U8)colour;
            any |= colour;
        }
        if (any) put(at, tx, ty, add_tile(px, 0, palette, SOLID));
    }
}
static void copy_layer(Source *from, int layer, int top, int z, int above) {
    const StageLayer *f = &from->stage->layers[layer];
    int at = wide_layer(top - above, f->r, f->b + above, z, 1), i;
    s_stage->layers[at].scrollX = f->scrollX;
    s_stage->layers[at].scrollY = f->scrollY;
    s_stage->layers[at].kind = f->kind;
    for (i = 0; i < 16; i++) memcpy(s_stage->layers[at].colours[i], f->colours[i], 3);
    for (i = 0; i < f->r * f->b; i++) {
        int cell = from->stage->cells[layer][i];
        s_stage->cells[at][i + above * f->r] = (U16)(tile_from(from, cell & 0xFFF) | (cell & 0xF000));
    }
    if (above) add_top(from, layer, at, above);
}

static void make_ground(Source *weed) {
    static const Piece k_wide = { 0, 46, 14, 11, 16 }, k_tall = { 0, 35, 10, 6, 20 }, k_shelf = { 0, 13, 11, 10, 19 };
    int at = new_layer(0, 0, WIDTH, HEIGHT, 950, 1), i;
    StageLayer *l = &s_stage->layers[at];
    l->limitTop = l->limitBottom = l->limitLeft = l->limitRight = 1;
    place(weed, &k_shelf, at, 10, HEIGHT - 16);
    place(weed, &k_tall, at, 24, HEIGHT - 20);
    place(weed, &k_tall, at, 61, HEIGHT - 17);
    place(weed, &k_shelf, at, 72, HEIGHT - 21);
    for (i = 0; i <= WIDTH / 10; i++) place(weed, &k_wide, at, i * 10 - 1, HEIGHT - 9);
    for (i = 0; i < HEIGHT; i++) {          /* he cannot fall past the sides */
        stage_set_kind(s_stage, 0, i, 0x65);
        stage_set_kind(s_stage, WIDTH - 1, i, 0x65);
    }
}

static void make_things(void) {
    int row, i;
    s_stage->header.startX = 45;
    s_stage->header.startY = 8;
    /* A way down to follow: it swings wider and wider. */
    for (row = 50; row < HEIGHT - 60; row += 60) for (i = 0; i < 12; i++) {
        float t = (float)(row + i * 3), wide = 4 + t / 24;
        thing(2, 2, 45 * 16 + (int)(sinf(t * 0.045f) * wide * 16), (row + i * 3) * 16);
    }
    bow(12, HEIGHT - 17, 5, 12); bow(73, HEIGHT - 22, 5, 12); bow(24, HEIGHT - 21, 4, 10); bow(61, HEIGHT - 18, 4, 10);
    thing(10, 2, 54 * 16, HEIGHT * 16 - 8 * 16 - 32);           /* the flag */
    thing(3, 2, 34 * 16, HEIGHT * 16 - 9 * 16 - 8);
    thing(9, 2, 75 * 16, HEIGHT * 16 - 24 * 16);                /* a life */
}

/* ---- all of it ---- */

static int make(void) {
    static int tried;
    static Source weed, soar, clouds, gate;
    if (tried) return s_mapFile != 0;
    tried = 1;
    open_source(&weed, "WEED", 1);
    open_source(&soar, "SOAR", 2);
    open_source(&clouds, "CLOU", 1);
    open_source(&gate, "PHRO", 1);
    if (weed.stage && soar.stage && clouds.stage && gate.stage && weed.stage->layerCount > 5 && soar.stage->layerCount > 2 && clouds.stage->layerCount > 9) {
        /* YNT's, and the Universe Enema's for the glow. */
        const U8 *lists[4] = { stage_asset(weed.stage->mapFile, 600, 0), stage_asset(weed.stage->levelFile, 600, 0),
                               stage_asset(gate.stage->mapFile, 600, 0), stage_asset(gate.stage->levelFile, 600, 0) };
        begin(&weed, "FALL", "Free Fall", WIDTH, HEIGHT);
        s_stage->header.back[0] = 2; s_stage->header.back[1] = 2; s_stage->header.back[2] = 8;
        make_ground(&weed);
        make_sky();
        make_stars();
        make_moon(&soar);
        make_clouds(&clouds);
        /* As far up as they are there, once the camera is down. */
        copy_layer(&weed, 1, (int)(DOWN * 0.2f) / 16 + 3, 450, 0);
        copy_layer(&weed, 3, (int)(DOWN * 0.3333f) / 16 - 5, 550, 5);
        make_streaks();
        make_things();
        port_log("free fall: %d tiles in %d of %d cells, %d palettes, %d layers", s_tileCount, s_cells, MOST_CELLS, s_paletteCount, s_stage->layerCount);
        finish(&weed, lists, 4);
    }
    stage_close(weed.stage);
    stage_close(soar.stage);
    stage_close(clouds.stage);
    stage_close(gate.stage);
    return s_mapFile != 0;
}

static const OwnData *fall_data(void) { return make() ? &s_data : 0; }
static Stage *open_fall(void) { return make() ? open_made() : 0; }
__attribute__((constructor)) static void known(void) {
    static const OwnStage k_fall = { FALL_LEVEL, 13, "FALL", "Free Fall", 18, 1, fall_data, open_fall, fall_begun };
    own_stage_add(&k_fall);
}
