/* =============================================================================
 * editor.c  --  the level editor
 * =============================================================================
 * It works on a copy of one stage (stage.h) and draws it itself, at any size.
 * Going back to the game starts the stage again with the changes in it.
 * What the mouse did since the last picture is in `in`; the panels are drawn and
 * asked at the same time (button, number_row).
 *
 * PORT_EDIT=1 opens it at the start. PORT_EDIT_SCRIPT names a file of test input,
 * one step a picture: see read_script.
 * ========================================================================== */
#include "editor.h"

#if defined(PORT_HAVE_SDL2)
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "font.h"
#include "host_options.h"
#include "port_hal.h"
#include "port_runtime.h"
#include "stage.h"

typedef unsigned char U8;
typedef unsigned short U16;
typedef unsigned U32;

enum { TILE = 16, SCREEN_W = 320, SCREEN_H = 240, TILE_BITS = 0xFFF, WHOLE = 0x10000 };
enum { TOOL_TILES, TOOL_GROUND, TOOL_OBJECTS, TOOL_ZONES, TOOL_START, TOOLS };
enum { STAMP = 64, UNDO = 80 };
enum { WHITE = 0xFFFFFFFF, GREY = 0x9A9AA8FF, DARK = 0x16161EF0, LINE = 0x44445AFF, LIT = 0x3C6EC8FF, YELLOW = 0xFFD840FF,
       RED = 0xE04838FF, GREEN = 0x50D070FF };

/* ---- what is being edited ------------------------------------------------- */

static Stage *s_disc, *s_now;
static Stage *s_undo[UNDO], *s_redo[UNDO];
static int s_undos, s_redos;
static unsigned s_rev, s_saved, s_played, s_next_rev = 1;       /* of s_now */
static unsigned s_undo_rev[UNDO], s_redo_rev[UNDO];

static int s_tool, s_layer, s_hidden, s_show_ground, s_show_objects = 1, s_show_grid;
static double s_x, s_y, s_zoom = 2;             /* the level at the map's top left corner; pixels for each of its */
static struct { int w, h, kinds; U16 cell[STAMP * STAMP]; U8 kind[STAMP * STAMP]; } s_stamp;
static int s_with_ground, s_tint, s_kind = 2, s_object = -1, s_zone = -1, s_add = -1;
static int s_tile_scroll, s_list_scroll;
static char s_note[160];
static unsigned s_note_until;
static int s_leave, s_quit;                     /* 1 = back, 2 = play here, 3 = play from the start */
static int s_ask, s_ask_level, s_ask_stage;     /* not saved: 1 = another stage, 2 = the program ends */

static void note(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(s_note, sizeof(s_note), format, args);
    va_end(args);
    s_note_until = SDL_GetTicks() + 4000;
    port_log("editor: %s", s_note);
}

static void drop(Stage **list, int *count) {
    while (*count) stage_free_copy(list[--*count]);
}
/* Call this before every change. */
static void change(void) {
    if (s_undos == UNDO) {
        stage_free_copy(s_undo[0]);
        memmove(s_undo, s_undo + 1, sizeof(s_undo[0]) * (UNDO - 1));
        memmove(s_undo_rev, s_undo_rev + 1, sizeof(s_undo_rev[0]) * (UNDO - 1));
        s_undos--;
    }
    s_undo_rev[s_undos] = s_rev;
    s_undo[s_undos++] = stage_copy(s_now);
    drop(s_redo, &s_redos);
    s_rev = s_next_rev++;
}
static void step_back(int forward) {
    Stage **from = forward ? s_redo : s_undo, **to = forward ? s_undo : s_redo;
    unsigned *fromRev = forward ? s_redo_rev : s_undo_rev, *toRev = forward ? s_undo_rev : s_redo_rev;
    int *fromCount = forward ? &s_redos : &s_undos, *toCount = forward ? &s_undos : &s_redos;
    if (!*fromCount) { note(forward ? "Nothing to redo" : "Nothing to undo"); return; }
    toRev[*toCount] = s_rev;
    to[(*toCount)++] = s_now;
    s_now = from[--*fromCount];
    s_rev = fromRev[*fromCount];
    s_object = s_zone = -1;
}

/* ---- drawing -------------------------------------------------------------- */

static int U = 2;                               /* pixels for each dot of a letter */
static int s_w, s_h, s_map_w, s_map_t, s_map_b;
static GLuint s_font_tex, s_tiles_tex[2];       /* half mixed, added */
enum { ATLAS = 1024, ATLAS_ROW = ATLAS / TILE };

static void colour(U32 c) { glColor4ub((GLubyte)(c >> 24), (GLubyte)(c >> 16), (GLubyte)(c >> 8), (GLubyte)c); }
static void quad(double x, double y, double w, double h) {
    glBegin(GL_QUADS);
    glVertex2d(x, y); glVertex2d(x + w, y); glVertex2d(x + w, y + h); glVertex2d(x, y + h);
    glEnd();
}
static void box(double x, double y, double w, double h, U32 c) {
    glDisable(GL_TEXTURE_2D);
    colour(c);
    quad(x, y, w, h);
}
static void frame(double x, double y, double w, double h, double thick, U32 c) {
    box(x, y, w, thick, c);
    box(x, y + h - thick, w, thick, c);
    box(x, y + thick, thick, h - 2 * thick, c);
    box(x + w - thick, y + thick, thick, h - 2 * thick, c);
}

static GLuint new_texture(int w, int h, const void *rgba) {
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    return tex;
}

static void text_part(int x, int y, U32 c, const char *text, int most) {
    int i;
    if (!s_font_tex) {
        static U8 px[8][95 * 6 + 6][4];         /* 576 wide */
        int ch, col, row;
        for (ch = 0; ch < 95; ch++) for (col = 0; col < 5; col++) for (row = 0; row < 7; row++) {
            if (k_font[ch][col] >> row & 1) memset(px[row][ch * 6 + col], 255, 4);
        }
        s_font_tex = new_texture(576, 8, px);
    }
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, s_font_tex);
    colour(c);
    glBegin(GL_QUADS);
    for (i = 0; text[i] && i < most; i++, x += 6 * U) {
        int ch = text[i] - 32;
        double l = ch * 6 / 576.0, r = (ch * 6 + 5) / 576.0;
        if (ch <= 0 || ch >= 95) continue;
        glTexCoord2d(l, 0); glVertex2i(x, y);
        glTexCoord2d(r, 0); glVertex2i(x + 5 * U, y);
        glTexCoord2d(r, 1); glVertex2i(x + 5 * U, y + 8 * U);
        glTexCoord2d(l, 1); glVertex2i(x, y + 8 * U);
    }
    glEnd();
}
static void text(int x, int y, U32 c, const char *format, ...) {
    char buf[200];
    va_list args;
    va_start(args, format);
    vsnprintf(buf, sizeof(buf), format, args);
    va_end(args);
    text_part(x, y, c, buf, 1000);
}

/* ---- pictures from the disc ----------------------------------------------- */

static U32 get16(const U8 *p) { return p[0] | p[1] << 8; }
static U32 get32(const U8 *p) { return get16(p) | get16(p + 2) << 16; }

/* Colours are already multiplied by how solid they are: added ones have alpha 0. */
static void put_colour(U8 *to, U32 c, int blend) {
    int k, half = blend && c >> 15 && blend != 2, added = blend == 2 && c >> 15;
    if (!c) { memset(to, 0, 4); return; }
    for (k = 0; k < 3; k++) {
        int v = (int)(c >> k * 5 & 31) * 255 / 31;
        to[k] = (U8)(half ? v / 2 : v);
    }
    to[3] = half ? 128 : added ? 0 : 255;
}

typedef struct Picture { unsigned id; int w, h, x, y; U8 *px; GLuint tex; } Picture;
static Picture s_pictures[400];
static int s_picture_count;

/* The first frame of a sprite; w = 0 if the stage does not have it. */
static const Picture *picture(unsigned id) {
    const U8 *f, *a, *at, *data, *palette, *runs;
    Picture *p;
    int i, n, x = 0, y = 0;
    for (i = 0; i < s_picture_count; i++) if (s_pictures[i].id == id) return &s_pictures[i];
    if (s_picture_count == 400) return &s_pictures[0];
    p = &s_pictures[s_picture_count++];
    memset(p, 0, sizeof(*p));
    p->id = id;
    f = id ? stage_sprite(s_disc, id) : NULL;
    if (!f) return p;
    n = (int)get16(f);
    for (i = 0, a = f + 12; i < n && get32(a) != id; i++) a += 12;
    if (i == n || !get16(a + 4) || !get32(f + 8)) return p;
    at = f + get16(f + 2) + get16(a + 6);
    p->x = (short)get16(at + 6);
    p->y = (short)get16(at + 8);
    p->w = (int)get16(at + 10);
    p->h = (int)get16(at + 12);
    if (p->w < 1 || p->h < 1 || p->w > 512 || p->h > 512) { p->w = 0; return p; }
    runs = f + get32(f + 4) + get32(at + 32);
    palette = f + get32(f + 8);
    p->px = calloc((size_t)(p->w * p->h), 4);
    n = (int)get16(runs);
    data = runs + 2 + n * 2;
    for (i = 0; i < n; i++) {
        U32 run = get16(runs + 2 + i * 2);
        int copy = (int)(run & 255);
        if (run >> 15) { y++; x = 0; }
        for (x += (int)(run >> 8 & 127); copy > 0; copy--, x++, data++) {
            if (x < p->w && y < p->h) put_colour(p->px + (y * p->w + x) * 4, get16(palette + *data * 2), 0);
        }
    }
    p->tex = new_texture(p->w, p->h, p->px);
    return p;
}

static void make_tiles(void) {
    const U8 *pixels = stage_asset(s_disc->tileFile, 300, NULL), *which = stage_asset(s_disc->tileFile, 301, NULL);
    const U8 *flags = stage_asset(s_disc->tileFile, 302, NULL), *palettes = stage_asset(s_disc->tileFile, 400, NULL);
    const U8 *moving = stage_asset(s_disc->tileFile, 303, NULL);
    const StageHeader *h = &s_disc->header;
    int big = h->bigTiles, still = big + h->smallTiles, count = still + h->movingTiles, t, x, y, mode;
    static const unsigned SHEET = 0x21842018u;
    if (count > ATLAS_ROW * ATLAS_ROW - 1) count = ATLAS_ROW * ATLAS_ROW - 1;
    for (mode = 0; mode < 2; mode++) {
        U8 *px = calloc(ATLAS * ATLAS, 4);
        if (s_tiles_tex[mode]) glDeleteTextures(1, &s_tiles_tex[mode]);
        for (t = 0; pixels && which && palettes && t < count; t++) {
            int blend = flags && flags[t] & 1 ? mode + 1 : 0;
            U8 *to = px + (((t + 1) / ATLAS_ROW) * TILE * ATLAS + ((t + 1) % ATLAS_ROW) * TILE) * 4;
            const U8 *palette = palettes + get32(palettes + 12 + which[t] * 12);
            if (t >= still) {           /* a square of the sheet of moving ones */
                const Picture *p = picture(SHEET);
                int n = moving ? (int)get32(moving + (t - still) * 4) - 1 : -1, across = (p->w + 15) / 16;
                if (!p->px || n < 0) continue;
                for (y = 0; y < TILE; y++) for (x = 0; x < TILE; x++) {
                    int sx = n % across * TILE + x, sy = n / across * TILE + y;
                    if (sx < p->w && sy < p->h) memcpy(to + (y * ATLAS + x) * 4, p->px + (sy * p->w + sx) * 4, 4);
                }
                continue;
            }
            for (y = 0; y < TILE; y++) for (x = 0; x < TILE; x++) {
                int c = t < big ? pixels[t * 256 + y * 16 + x]
                                : pixels[big * 256 + (t - big) * 128 + y * 8 + x / 2] >> (x & 1) * 4 & 15;
                put_colour(to + (y * ATLAS + x) * 4, get16(palette + c * 2), blend);
            }
        }
        s_tiles_tex[mode] = new_texture(ATLAS, ATLAS, px);
        free(px);
    }
}

/* ---- the mouse ------------------------------------------------------------ */

static struct {
    int x, y;                                   /* in the window's pixels */
    int left, right, middle;                    /* held */
    int click, rclick, up, wheel;               /* since the last picture */
    int shift, ctrl;
} in;
static int s_used;                              /* a panel took the click */

static int over(int x, int y, int w, int h) {
    return !s_ask && in.x >= x && in.x < x + w && in.y >= y && in.y < y + h;
}
static int button_raw(int x, int y, int w, int h, int lit, int hot, const char *label) {
    int most = (w - 2 * U) / (6 * U);
    box(x, y, w, h, lit ? LIT : hot ? 0x34344AFF : 0x262634FF);
    text_part(x + 3 * U, y + (h - 7 * U) / 2, WHITE, label, most);
    if (!hot || !in.click) return 0;
    s_used = 1;
    return 1;
}
static int button(int x, int y, int w, int lit, const char *label) {
    int h = 11 * U;
    return button_raw(x, y, w, h, lit, over(x, y, w, h), label);
}

/* A number with - and +; the wheel changes it too. Returns by how much. */
static int number_row(int x, int y, int w, const char *label, const char *value) {
    int b = 11 * U, by = in.ctrl ? 100 : in.shift ? 10 : 1, d = 0;
    text(x + U, y + 2 * U, GREY, "%s", label);
    text_part(x + 58 * U, y + 2 * U, WHITE, value, (w - 58 * U - 2 * b) / (6 * U));
    if (over(x, y, w, b) && in.wheel) { d = in.wheel * by; in.wheel = 0; }
    if (button(x + w - 2 * b, y, b - U, 0, "-")) d = -by;
    if (button(x + w - b, y, b - U, 0, "+")) d = by;
    return d;
}

/* ---- layers --------------------------------------------------------------- */

static int layer_shown(int i) {
    const StageLayer *l = &s_now->layers[i];
    return l->kind != 3 && !l->skip && !(s_hidden >> i & 1);
}
static int moves_with_map(int i) {
    const StageLayer *l = &s_now->layers[i];
    return l->scrollX == WHOLE && l->scrollY == WHOLE && !l->fromRight && !l->fromBottom;
}
static double limit(double v, double low, double high) { return v < low || high < low ? low : v > high ? high : v; }

/* How far a layer is from its place in the level, when the game's camera is on
 * the middle of the map. As World::MakeLayers and the layers' own Place do it. */
static void layer_shift(int i, double *dx, double *dy) {
    const StageLayer *l = &s_now->layers[i];
    double cx = floor(limit(s_x + s_map_w / s_zoom / 2 - SCREEN_W / 2, 0, s_now->header.width * TILE - SCREEN_W));
    double cy = floor(limit(s_y + (s_map_b - s_map_t) / s_zoom / 2 - SCREEN_H / 2, 0, s_now->header.height * TILE - SCREEN_H));
    double ox = floor(cx * l->scrollX / WHOLE), oy = floor(cy * l->scrollY / WHOLE);
    if (l->fromRight) ox = l->w * TILE - SCREEN_W - ox;
    if (l->fromBottom) oy = l->h * TILE - SCREEN_H - oy;
    *dx = moves_with_map(i) ? 0 : cx - ox;
    *dy = moves_with_map(i) ? 0 : cy - oy;
}
static int wrap(int v, int n) { v %= n; return v < 0 ? v + n : v; }

/* The cell of a layer under a place on the map. */
static int cell_at(int i, double wx, double wy, int *col, int *row) {
    const StageLayer *l = &s_now->layers[i];
    double dx, dy;
    layer_shift(i, &dx, &dy);
    *col = (int)floor((wx - dx) / TILE);
    *row = (int)floor((wy - dy) / TILE);
    if (l->repeatY && l->w > 0) *col = wrap(*col, l->w);
    if ((l->repeatX || l->stretchX) && l->h > 0) *row = wrap(*row, l->h);
    *col -= l->l;
    *row -= l->t;
    return *col >= 0 && *row >= 0 && *col < l->r && *row < l->b;
}

static void tile_quad(int cell, double x, double y, double size) {
    int t = cell & TILE_BITS;
    double u = (t % ATLAS_ROW) / (double)ATLAS_ROW, v = (t / ATLAS_ROW) / (double)ATLAS_ROW, d = 1.0 / ATLAS_ROW;
    glTexCoord2d(u, v); glVertex2d(x, y);
    glTexCoord2d(u + d, v); glVertex2d(x + size, y);
    glTexCoord2d(u + d, v + d); glVertex2d(x + size, y + size);
    glTexCoord2d(u, v + d); glVertex2d(x, y + size);
}
/* A colour of 128 leaves a tile as it is, so everything is drawn doubled. */
static void tiles_on(int mode) {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, s_tiles_tex[mode]);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_RGB_SCALE, 2);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
}
static void tiles_off(void) {
    glTexEnvi(GL_TEXTURE_ENV, GL_RGB_SCALE, 1);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

static double to_x(double wx) { return floor((wx - s_x) * s_zoom + 0.5); }
static double to_y(double wy) { return floor((wy - s_y) * s_zoom + 0.5) + s_map_t; }

static void draw_layer(int i) {
    const StageLayer *l = &s_now->layers[i];
    const U16 *cells = s_now->cells[i];
    int wx = l->repeatY ? l->w : 0, wy = l->repeatX || l->stretchX ? l->h : 0, c, r, c0, c1, r0, r1;
    double dx, dy, right = s_x + s_map_w / s_zoom, bottom = s_y + (s_map_b - s_map_t) / s_zoom;
    /* Other layers are dimmed while one is painted on. */
    int dim = s_tool == TOOL_TILES && i != s_layer && s_now->layerCount > 1;
    layer_shift(i, &dx, &dy);
    c0 = (int)floor((s_x - dx) / TILE); c1 = (int)floor((right - dx) / TILE);
    r0 = (int)floor((s_y - dy) / TILE); r1 = (int)floor((bottom - dy) / TILE);
    if (!wx) { if (c0 < l->l) c0 = l->l; if (c1 >= l->l + l->r) c1 = l->l + l->r - 1; }
    if (!wy) { if (r0 < l->t) r0 = l->t; if (r1 >= l->t + l->b) r1 = l->t + l->b - 1; }
    tiles_on(l->kind == 1);
    glBegin(GL_QUADS);
    for (r = r0; r <= r1; r++) {
        int row = (wy ? wrap(r, wy) : r) - l->t;
        if (row < 0 || row >= l->b) continue;
        for (c = c0; c <= c1; c++) {
            int col = (wx ? wrap(c, wx) : c) - l->l, cell;
            const U8 *t;
            if (col < 0 || col >= l->r || !((cell = cells[row * l->r + col]) & TILE_BITS)) continue;
            t = l->colours[cell >> 12];
            glColor3ub((GLubyte)(dim ? t[0] * 5 / 8 : t[0]), (GLubyte)(dim ? t[1] * 5 / 8 : t[1]), (GLubyte)(dim ? t[2] * 5 / 8 : t[2]));
            {
                double x = to_x(c * TILE + dx), y = to_y(r * TILE + dy);
                tile_quad(cell, x, y, to_x((c + 1) * TILE + dx) - x);
            }
        }
    }
    glEnd();
    tiles_off();
}

/* ---- the ground ----------------------------------------------------------- */

/* From Player::HitTile, IsPole and the like. */
static const struct { int kind; const char *name; U32 colour; } k_kinds[] = {
    { 0, "Nothing", GREY }, { 0x65, "Wall", 0x4890FFFF }, { 0x5B, "Pit: death", 0xFF2020FF },
    { 0x7D, "Pole", 0xFFB020FF }, { 0x53, "Lift", 0x40E0E0FF },
    { 0xB5, "Hurts, throws down right", RED }, { 0xB6, "Hurts, throws down", RED }, { 0xB7, "Hurts, throws down left", RED },
    { 0xC9, "Hurts, throws right", RED }, { 0xCB, "Hurts, throws left", RED },
    { 0xDD, "Hurts, throws up right", RED }, { 0xDE, "Hurts, throws up", RED }, { 0xDF, "Hurts, throws up left", RED },
};
enum { KINDS = sizeof(k_kinds) / sizeof(k_kinds[0]) };

static const char *kind_name(int kind) {
    static char buf[40];
    int i;
    for (i = 0; i < KINDS; i++) if (k_kinds[i].kind == kind) return k_kinds[i].name;
    if (kind < 0x3C) {
        int a = port_editor_slope(kind, 0), b = port_editor_slope(kind, 15);
        if (a == 16 && b == 16) return "Ground";
        if (a == b) snprintf(buf, sizeof(buf), "Ground, %d high", a);
        else snprintf(buf, sizeof(buf), "Slope, %d to %d", a, b);
        return buf;
    }
    snprintf(buf, sizeof(buf), "Kind %02X", kind);
    return buf;
}
static void draw_kind(int kind, double x, double y, double size, int alpha) {
    int i;
    U32 c = 0xC060FF00;
    if (!kind) return;
    if (kind < 0x3C) {
        box(x, y, 0, 0, 0x50D07000 | (U32)alpha);
        glBegin(GL_QUADS);
        for (i = 0; i < 16; i++) {
            double h = port_editor_slope(kind, i) * size / 16, l = x + i * size / 16, r = x + (i + 1) * size / 16;
            if (h > 0) { glVertex2d(l, y + size - h); glVertex2d(r, y + size - h); glVertex2d(r, y + size); glVertex2d(l, y + size); }
        }
        glEnd();
        return;
    }
    for (i = 0; i < KINDS; i++) if (k_kinds[i].kind == kind) c = k_kinds[i].colour & 0xFFFFFF00;
    box(x, y, size, size, c | (U32)alpha);
    if (size >= 14 * U) text((int)x + U, (int)y + U, WHITE, "%02X", kind);
}
static void draw_ground(int alpha) {
    int x, y, r = (int)((s_x + s_map_w / s_zoom) / TILE), b = (int)((s_y + (s_map_b - s_map_t) / s_zoom) / TILE);
    for (y = (int)limit(floor(s_y / TILE), 0, 1e6); y <= b && y < s_now->header.height; y++) {
        for (x = (int)limit(floor(s_x / TILE), 0, 1e6); x <= r && x < s_now->header.width; x++) {
            int kind = stage_kind_at(s_now, x, y);
            if (kind) draw_kind(kind, to_x(x * TILE), to_y(y * TILE), to_x((x + 1) * TILE) - to_x(x * TILE), alpha);
        }
    }
}

/* ---- objects -------------------------------------------------------------- */

static const ObjectKind *object_kind(const StageObject *o) {
    const ObjectKind *found = NULL;
    int i;
    for (i = 0; i < g_objectKindCount; i++) {
        const ObjectKind *k = &g_objectKinds[i];
        if (k->type != o->type || k->layer != (o->layer & 15)) continue;
        if (k->group == o->group || k->group < 0) return k;
        if (!found) found = k;
    }
    return found;
}
static const char *object_name(const StageObject *o) {
    static char buf[32];
    const ObjectKind *k = object_kind(o);
    if (k) return k->name;
    snprintf(buf, sizeof(buf), "%d:%d, not used", o->layer, o->type);
    return buf;
}
/* What to draw and click, in the level. */
static const Picture *object_box(const StageObject *o, double *x, double *y, double *w, double *h) {
    const ObjectKind *k = object_kind(o);
    const Picture *p = k ? picture(k->sprite) : NULL;
    if (p && p->w) {
        *x = o->x + p->x; *y = o->y + p->y; *w = p->w; *h = p->h;
        return p;
    }
    *x = o->x - 8; *y = o->y - 8; *w = *h = 16;
    return NULL;
}
static void draw_picture(const Picture *p, double x, double y, double w, double h, U32 c) {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, p->tex);
    colour(c);
    glBegin(GL_QUADS);
    glTexCoord2d(0, 0); glVertex2d(x, y);
    glTexCoord2d(1, 0); glVertex2d(x + w, y);
    glTexCoord2d(1, 1); glVertex2d(x + w, y + h);
    glTexCoord2d(0, 1); glVertex2d(x, y + h);
    glEnd();
}
static void draw_objects(void) {
    int i, faint = s_tool != TOOL_OBJECTS;
    for (i = 0; i < s_now->objectCount; i++) {
        const StageObject *o = &s_now->objects[i];
        double x, y, w, h;
        const Picture *p = object_box(o, &x, &y, &w, &h);
        double l = to_x(x), t = to_y(y);
        w *= s_zoom; h *= s_zoom;
        if (l > s_map_w || t > s_map_b || l + w < 0 || t + h < s_map_t) continue;
        if (p) {
            draw_picture(p, l, t, w, h, faint ? 0xFFFFFFB0 : WHITE);
        } else {
            box(l, t, w, h, 0xC060FF60);
            frame(l, t, w, h, 1, 0xC060FFFF);
            if (s_zoom >= 1.5) text((int)l, (int)(t + h) + 1, 0xE0B0FFFF, "%s", object_name(o));
        }
        if (faint) continue;
        if (i == s_object) {
            frame(l - 2, t - 2, w + 4, h + 4, 2, YELLOW);
            frame(to_x(o->l), to_y(o->t), (o->r - o->l) * s_zoom, (o->b - o->t) * s_zoom, 1, 0xFFD840A0);
        } else if (in.x >= l && in.x < l + w && in.y >= t && in.y < t + h && in.x < s_map_w && s_add < 0) {
            frame(l - 1, t - 1, w + 2, h + 2, 1, WHITE);
        }
    }
}
static int object_at(double wx, double wy) {
    int i;
    for (i = s_now->objectCount - 1; i >= 0; i--) {
        double x, y, w, h;
        object_box(&s_now->objects[i], &x, &y, &w, &h);
        if (wx >= x && wx < x + w && wy >= y && wy < y + h) return i;
    }
    return -1;
}
static void move_object(StageObject *o, int x, int y) {
    int dx = x - o->x, dy = y - o->y;
    o->x = (short)x; o->y = (short)y;
    o->l = (short)(o->l + dx); o->r = (short)(o->r + dx);
    o->t = (short)(o->t + dy); o->b = (short)(o->b + dy);
}
static void add_object(const StageObject *o) {
    if (s_now->objectCount == STAGE_OBJECTS) { note("The stage is full"); return; }
    s_object = s_now->objectCount++;
    s_now->objects[s_object] = *o;
    s_now->from[s_object] = -1;
}
static void remove_object(int i) {
    int n = s_now->objectCount - i - 1;
    memmove(&s_now->objects[i], &s_now->objects[i + 1], (size_t)n * sizeof(StageObject));
    memmove(&s_now->from[i], &s_now->from[i + 1], (size_t)n * sizeof(short));
    s_now->objectCount--;
    s_object = -1;
}
/* A new one is like one that the stage has already: its group and channel mean
 * something there. */
static void place_new(const ObjectKind *k, int x, int y) {
    StageObject o;
    int i;
    memset(&o, 0, sizeof(o));
    for (i = 0; i < s_disc->objectCount; i++) if (object_kind(&s_disc->objects[i]) == k) break;
    if (i < s_disc->objectCount) {
        o = s_disc->objects[i];
    } else {
        o.type = k->type;
        o.layer = k->layer;
        o.channel = k->channel;
        o.group = k->group < 0 ? 0 : k->group;
        o.l = k->l; o.t = k->t; o.r = k->r; o.b = k->b;
    }
    move_object(&o, x, y);
    add_object(&o);
}
/* Only what the stage has pictures for, or uses, can be added. */
static int object_offered(const ObjectKind *k) {
    int i;
    if (k->sprite) return picture(k->sprite)->w != 0;
    for (i = 0; i < s_disc->objectCount; i++) if (object_kind(&s_disc->objects[i]) == k) return 1;
    return 0;
}

/* ---- zones ---------------------------------------------------------------- */

/* From Player::CheckTiles and GameState::ZoneTint. */
static const char *zone_name(unsigned kind) {
    static char buf[32];
    switch (kind) {
    case 0: return "To another stage";
    case 0x2D: return "Out, or 3 Swirly Qs";
    case 42: return "Slide";
    case 61: return "Wind left";
    case 62: return "Wind right";
    case 63: return "Strong wind left";
    case 64: return "Strong wind right";
    case 65: return "Updraught";
    case 81: return "Camera across: 1";
    case 101: return "Camera across: 0";
    case 121: return "Camera across: 2";
    case 82: return "Camera up/down: 1";
    case 102: return "Camera up/down: 0";
    case 122: return "Camera up/down: 2";
    }
    if (kind >= 2 && kind <= 7) snprintf(buf, sizeof(buf), "Voices: mode %u", kind - 2);
    else if (kind >= 21 && kind <= 40) snprintf(buf, sizeof(buf), "Player's colour %u", kind - 21);
    else if (kind >= 50 && kind <= 59) snprintf(buf, sizeof(buf), "Secret %u", kind - 50);
    else snprintf(buf, sizeof(buf), "Zone %u", kind);
    return buf;
}
static void draw_zones(void) {
    int i;
    for (i = 0; i < s_now->zoneCount; i++) {
        const StageZone *z = &s_now->zones[i];
        double x = to_x(z->l), y = to_y(z->t), w = to_x(z->r) - x, h = to_y(z->b) - y;
        U32 c = z->kind == 0 || z->kind == 0x2D ? 0x50FF80FF : z->kind == 42 || (z->kind >= 61 && z->kind <= 65) ? 0x60C0FFFF : 0xFF9040FF;
        box(x, y, w, h, (c & 0xFFFFFF00) | (i == s_zone ? 0x50 : 0x22));
        frame(x, y, w, h, i == s_zone ? 2 : 1, i == s_zone ? YELLOW : c);
        if (w > 60 * U || i == s_zone) text((int)x + 3, (int)y + 3, WHITE, "%s", zone_name(z->kind));
        if (i == s_zone) box(x + w - 5 * U, y + h - 5 * U, 5 * U, 5 * U, YELLOW);
    }
}
static int zone_at(double x, double y) {
    int i, best = -1, size = 0;                 /* the smallest one */
    for (i = 0; i < s_now->zoneCount; i++) {
        const StageZone *z = &s_now->zones[i];
        int area = (z->r - z->l) * (z->b - z->t);
        if (x < z->l || y < z->t || x >= z->r || y >= z->b || (best >= 0 && area > size)) continue;
        best = i;
        size = area;
    }
    return best;
}
static void remove_zone(int i) {
    int n = s_now->zoneCount - i - 1;
    memmove(&s_now->zones[i], &s_now->zones[i + 1], (size_t)n * sizeof(StageZone));
    memmove(&s_now->zoneFrom[i], &s_now->zoneFrom[i + 1], (size_t)n * sizeof(short));
    s_now->zoneCount--;
    s_zone = -1;
}

/* ---- opening and saving --------------------------------------------------- */

static int dirty(void) { return s_now && s_rev != s_saved; }

static void look_at(double x, double y) {
    s_x = x - s_map_w / s_zoom / 2;
    s_y = y - (s_map_b - s_map_t) / s_zoom / 2;
}

static int open_stage(int level, int stage) {
    Stage *disc = stage_open(level, stage);
    int i, bad, most = -1;
    if (!disc) { note("This stage cannot be read"); return 0; }
    if (s_now) stage_set_live(NULL, -1, 0);
    drop(s_undo, &s_undos);
    drop(s_redo, &s_redos);
    stage_free_copy(s_now);
    stage_close(s_disc);
    for (i = 0; i < s_picture_count; i++) {
        if (s_pictures[i].tex) glDeleteTextures(1, &s_pictures[i].tex);
        free(s_pictures[i].px);
    }
    s_picture_count = 0;
    s_disc = disc;
    s_now = stage_copy(disc);
    bad = stage_load(s_now, stage_path(disc->id, stage));
    if (bad > 0) note("%d lines of the stage file were not understood", bad);
    s_rev = s_saved = s_next_rev++;
    s_played = 0;                               /* the game may be somewhere else */
    s_object = s_zone = s_add = -1;
    s_hidden = s_tile_scroll = s_list_scroll = 0;
    memset(&s_stamp, 0, sizeof(s_stamp));
    s_stamp.w = s_stamp.h = 1;
    s_layer = 0;
    for (i = 0; i < s_now->layerCount; i++) {   /* the busiest that moves with the map */
        int n = moves_with_map(i) && layer_shown(i) ? s_now->layers[i].tiles : 0;
        if (n > most) { most = n; s_layer = i; }
    }
    make_tiles();
    look_at(s_now->header.startX * TILE + 8, s_now->header.startY * TILE - 40);
    return 1;
}

static void save(void) {
    const char *path = stage_path(s_now->id, s_now->stage);
    if (!path) { note("There is nowhere to save (set PORT_STAGES)"); return; }
    if (!stage_save(s_now, s_disc, path)) { note("Could not write %s", path); return; }
    s_saved = s_rev;
    note("Saved %s", path);
}
void port_editor_rescue(void) {
    char path[1300];
    const char *p = s_now ? stage_path(s_now->id, s_now->stage) : NULL;
    if (!p || !dirty()) return;
    snprintf(path, sizeof(path), "%.*s.unsaved.txt", (int)strlen(p) - 4, p);
    if (stage_save(s_now, s_disc, path)) port_log("editor: changes that were not saved are in %s", path);
}

static void go_to(int level, int stage) {
    if (dirty()) {
        s_ask = 1;
        s_ask_level = level;
        s_ask_stage = stage;
    } else {
        open_stage(level, stage);
    }
}

/* ---- the panels ----------------------------------------------------------- */

static StageLevel s_levels[32];
static int s_level_count;

static void draw_bar(void) {
    static const char *const names[TOOLS] = { "1 Tiles", "2 Ground", "3 Things", "4 Zones", "5 Start" };
    int x = 2 * U, y = 2 * U, i, level = s_now->level, stages = s_levels[level].stages;
    char buf[64];
    box(0, 0, s_w, s_map_t, DARK);
    if (button(x, y, 10 * U, 0, "<")) go_to((level + s_level_count - 1) % s_level_count, 1);
    x += 11 * U;
    snprintf(buf, sizeof(buf), "%s %s%s", s_now->id, s_now->name, dirty() ? " *" : "");
    text_part(x + 2 * U, y + 2 * U, YELLOW, buf, 18);
    x += 112 * U;
    if (button(x, y, 10 * U, 0, ">")) go_to((level + 1) % s_level_count, 1);
    x += 13 * U;
    for (i = 1; i <= stages; i++, x += 11 * U) {
        snprintf(buf, sizeof(buf), "%d", i);
        if (button(x, y, 10 * U, i == s_now->stage, buf) && i != s_now->stage) go_to(level, i);
    }
    y += 13 * U;
    x = 2 * U;
    for (i = 0; i < TOOLS; i++) {
        int w = ((int)strlen(names[i]) * 6 + 5) * U;
        if (button(x, y, w, s_tool == i, names[i])) { s_tool = i; s_add = -1; }
        x += w + U;
    }
    x += 4 * U;
    if (button(x, y, 29 * U, 0, "Undo")) step_back(0);
    x += 30 * U;
    if (button(x, y, 29 * U, 0, "Redo")) step_back(1);
    x += 30 * U;
    if (button(x, y, 29 * U, dirty(), "Save")) save();
    x = s_w - 2 * U;
    if (button(x -= 53 * U, 2 * U, 52 * U, 0, "F5 Here")) s_leave = 2;
    if (button(x -= 59 * U, 2 * U, 58 * U, 0, "F6 Start")) s_leave = 3;
}

/* Shows a list; draws a row through `row`, which returns 1 if it was chosen. */
static void list(int x, int y, int w, int h, int count, int height, int (*row)(int i, int x, int y, int w)) {
    int shown = h / height, i;
    if (over(x, y, w, h) && in.wheel) { s_list_scroll -= in.wheel * 3; in.wheel = 0; }
    s_list_scroll = (int)limit(s_list_scroll, 0, count - shown);
    for (i = 0; i < shown && i + s_list_scroll < count; i++) row(i + s_list_scroll, x, y + i * height, w - 3 * U);
    if (count > shown) {
        box(x + w - 2 * U, y, 2 * U, h, 0x262634FF);
        box(x + w - 2 * U, y + h * s_list_scroll / count, 2 * U, h * shown / count, GREY);
    }
}

static void tiles_panel(int x, int y, int w) {
    StageLayer *l;
    int i, each = 16 * U / 2 + U / 2, across, rows, total, r, c, h, n;
    static int from = -1;
    char buf[64];
    double scale;
    text(x, y, GREY, "Front layer first");
    y += 10 * U;
    for (n = 0; n < s_now->layerCount; n++) {   /* the frontmost first */
        int rank;
        for (i = 0; i < s_now->layerCount; i++) {
            const StageLayer *a = &s_now->layers[i];
            for (rank = r = 0; r < s_now->layerCount; r++) {
                const StageLayer *b = &s_now->layers[r];
                if (r != i && (b->z > a->z || (b->z == a->z && r > i))) rank++;
            }
            if (rank == n) break;
        }
        l = &s_now->layers[i];
        if (y > s_map_b - 150 * U) break;
        if (button(x, y, 10 * U, 0, l->kind == 3 || l->skip ? "-" : s_hidden >> i & 1 ? " " : "o")) s_hidden ^= 1 << i;
        snprintf(buf, sizeof(buf), "%d: %dx%d%s", i, l->r, l->b, moves_with_map(i) ? " map" : "");
        if (button(x + 11 * U, y, w - 11 * U, i == s_layer, buf)) { s_layer = i; s_hidden &= ~(1 << i); }
        y += 12 * U;
    }
    l = &s_now->layers[s_layer];
    if (button(x, y, 50 * U, s_with_ground, "+Ground")) s_with_ground = !s_with_ground;
    if (button(x + 52 * U, y, 46 * U, s_stamp.w == 1 && s_stamp.h == 1 && !s_stamp.cell[0], "Erase")) {
        s_stamp.w = s_stamp.h = 1;
        s_stamp.cell[0] = 0;
        s_stamp.kinds = 0;
    }
    y += 13 * U;
    snprintf(buf, sizeof(buf), "%d", s_tint);
    n = number_row(x, y, w, "Colour", buf);
    box(x + 74 * U, y + U, 9 * U, 9 * U, (U32)(l->colours[s_tint][0] * 255 / 255) << 24 | (U32)l->colours[s_tint][1] << 16 | (U32)l->colours[s_tint][2] << 8 | 255);
    if (n) {
        s_tint = (s_tint + (n > 0 ? 1 : 15)) & 15;
        for (i = 0; i < s_stamp.w * s_stamp.h; i++) {
            if (s_stamp.cell[i]) s_stamp.cell[i] = (U16)((s_stamp.cell[i] & TILE_BITS) | s_tint << 12);
        }
    }
    y += 13 * U;
    /* All the tiles of the stage. */
    h = s_map_b - y - 2 * U;
    across = (w - 3 * U) / each;
    total = s_now->header.bigTiles + s_now->header.smallTiles + s_now->header.movingTiles;
    rows = h / each;
    if (over(x, y, w, h) && in.wheel) { s_tile_scroll -= in.wheel * 2; in.wheel = 0; }
    s_tile_scroll = (int)limit(s_tile_scroll, 0, total / across + 1 - rows);
    scale = each - 1;
    tiles_on(0);
    glColor3ub(l->colours[s_tint][0], l->colours[s_tint][1], l->colours[s_tint][2]);
    glBegin(GL_QUADS);
    for (r = 0; r < rows; r++) for (c = 0; c < across; c++) {
        n = (r + s_tile_scroll) * across + c;
        if (n > 0 && n <= total) tile_quad(n, x + c * each, y + r * each, scale);
    }
    glEnd();
    tiles_off();
    if (over(x, y, across * each, rows * each)) {
        c = (in.x - x) / each;
        r = (in.y - y) / each + s_tile_scroll;
        n = r * across + c;
        frame(x + c * each - 1, y + (r - s_tile_scroll) * each - 1, each + 1, each + 1, 1, WHITE);
        if (in.click) { from = n; s_used = 1; }
        if (from >= 0 && in.left) {             /* drag for a block of them */
            int c0 = from % across < c ? from % across : c, c1 = from % across > c ? from % across : c;
            int r0 = from / across < r ? from / across : r, r1 = from / across > r ? from / across : r;
            s_stamp.w = c1 - c0 + 1;
            s_stamp.h = r1 - r0 + 1 < STAMP ? r1 - r0 + 1 : STAMP;
            s_stamp.kinds = 0;
            for (r = 0; r < s_stamp.h; r++) for (c = 0; c < s_stamp.w; c++) {
                n = (r0 + r) * across + c0 + c;
                s_stamp.cell[r * s_stamp.w + c] = (U16)(n > 0 && n <= total ? n | s_tint << 12 : 0);
            }
        }
    }
    if (!in.left) from = -1;
    if (s_stamp.w * s_stamp.h == 1 && s_stamp.cell[0]) {
        n = s_stamp.cell[0] & TILE_BITS;
        r = n / across - s_tile_scroll;
        if (r >= 0 && r < rows) frame(x + n % across * each - 1, y + r * each - 1, each + 1, each + 1, U, YELLOW);
    }
}

static int kind_row(int i, int x, int y, int w) {
    static int order[256], count;
    int k;
    char buf[48];
    if (!count) {
        for (k = 0; k < KINDS; k++) order[count++] = k_kinds[k].kind;
        for (k = 2; k < 0x3C; k++) {
            int c, any = 0;
            for (c = 0; c < 16; c++) any |= port_editor_slope(k, c);
            if (any) order[count++] = k;
        }
    }
    if (i < 0) return count;
    k = order[i];
    snprintf(buf, sizeof(buf), "  %s", kind_name(k));
    if (button(x, y, w, s_kind == k, buf)) s_kind = k;
    draw_kind(k, x + U, y + U, 9 * U, 255);
    return 0;
}

static int s_offered[400], s_offered_count;
static int object_row(int i, int x, int y, int w) {
    const ObjectKind *k = &g_objectKinds[s_offered[i]];
    const Picture *p = picture(k->sprite);
    int h = 20 * U;
    if (button_raw(x, y, w, h - U, s_add == s_offered[i], over(x, y, w, h - U), "")) s_add = s_add == s_offered[i] ? -1 : s_offered[i];
    if (p->w) {
        double size = 18.0 * U / (p->w > p->h ? p->w : p->h);
        if (size > U) size = U;
        draw_picture(p, x + 10 * U - p->w * size / 2, y + 9.5 * U - p->h * size / 2, p->w * size, p->h * size, WHITE);
    }
    text_part(x + 22 * U, y + 2 * U, WHITE, k->name, (w - 22 * U) / (6 * U));
    if ((int)strlen(k->name) > (w - 22 * U) / (6 * U)) text(x + 22 * U, y + 11 * U, WHITE, "%s", k->name + (w - 22 * U) / (6 * U));
    return 0;
}

static void value_row(int x, int *y, int w, const char *label, void *field, int bytes) {
    int v = bytes == 1 ? *(U8 *)field : bytes == 2 ? *(short *)field : *(int *)field, d;
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", v);
    d = number_row(x, *y, w, label, buf);
    *y += 12 * U;
    if (!d) return;
    /* `field` is in s_now, and change() copies away from it. */
    change();
    v += d;
    if (bytes == 1) *(U8 *)field = (U8)limit(v, 0, 255);
    else if (bytes == 2) *(short *)field = (short)limit(v, -32768, 32767);
    else *(int *)field = v;
}

static void objects_panel(int x, int y, int w) {
    int i;
    if (s_object >= 0) {
        StageObject *o = &s_now->objects[s_object];
        int ox = o->x, oy = o->y, half = w / 2 - U;
        text(x, y, YELLOW, "%s", object_name(o));
        y += 10 * U;
        text(x, y, GREY, "layer %d type %d", o->layer, o->type);
        y += 10 * U;
        value_row(x, &y, w, "X", &o->x, 2);
        value_row(x, &y, w, "Y", &o->y, 2);
        if (o->x != ox || o->y != oy) {         /* where it is made goes along */
            int nx = o->x, ny = o->y;
            o->x = (short)ox; o->y = (short)oy;
            move_object(o, nx, ny);
        }
        value_row(x, &y, w, "Group", &o->group, 4);
        value_row(x, &y, w, "Channel", &o->channel, 1);
        text(x, y + U, GREY, "Made when seen:");
        y += 10 * U;
        value_row(x, &y, w, "Left", &o->l, 2);
        value_row(x, &y, w, "Top", &o->t, 2);
        value_row(x, &y, w, "Right", &o->r, 2);
        value_row(x, &y, w, "Bottom", &o->b, 2);
        if (button(x, y, half, 0, "Copy")) {
            StageObject n = *o;
            change();
            move_object(&n, n.x + 16, n.y);
            add_object(&n);
        }
        if (button(x + w / 2, y, half, 0, "Delete")) { change(); remove_object(s_object); }
        y += 15 * U;
    }
    text(x, y, GREY, "Add (%d in stage)", s_now->objectCount);
    y += 10 * U;
    for (i = s_offered_count = 0; i < g_objectKindCount && s_offered_count < 400; i++) {
        if (object_offered(&g_objectKinds[i])) s_offered[s_offered_count++] = i;
    }
    list(x, y, w, s_map_b - y - 2 * U, s_offered_count, 20 * U, object_row);
}

static void zones_panel(int x, int y, int w) {
    if (button(x, y, w, 0, "New zone")) {
        StageZone z = { 0, 0, 0, 0, 102, 0 };
        z.l = (short)(((int)(s_x + s_map_w / s_zoom / 2) & ~15) - 32);
        z.t = (short)(((int)(s_y + (s_map_b - s_map_t) / s_zoom / 2) & ~15) - 32);
        z.r = (short)(z.l + 64);
        z.b = (short)(z.t + 64);
        if (s_now->zoneCount < STAGE_ZONES) {
            change();
            s_zone = s_now->zoneCount++;
            s_now->zones[s_zone] = z;
            s_now->zoneFrom[s_zone] = -1;
        }
    }
    y += 15 * U;
    if (s_zone >= 0) {
        StageZone *z = &s_now->zones[s_zone];
        text(x, y, YELLOW, "%s", zone_name(z->kind));
        y += 10 * U;
        value_row(x, &y, w, "Kind", &z->kind, 4);
        value_row(x, &y, w, z->kind == 0 ? "Stage" : "Value", &z->arg, 4);
        value_row(x, &y, w, "Left", &z->l, 2);
        value_row(x, &y, w, "Top", &z->t, 2);
        value_row(x, &y, w, "Right", &z->r, 2);
        value_row(x, &y, w, "Bottom", &z->b, 2);
        if (button(x, y, w / 2, 0, "Delete")) { change(); remove_zone(s_zone); }
        y += 15 * U;
    }
    text(x, y, GREY, "%d zones.", s_now->zoneCount);
    text(x, y + 10 * U, GREY, "The first one in");
    text(x, y + 19 * U, GREY, "the list counts.");
}

static void draw_panel(void) {
    int x = s_map_w + 3 * U, w = s_w - x - 2 * U, y = s_map_t + 3 * U;
    box(s_map_w, s_map_t, s_w - s_map_w, s_h - s_map_t, DARK);
    box(s_map_w, s_map_t, 1, s_h - s_map_t, LINE);
    switch (s_tool) {
    case TOOL_TILES: tiles_panel(x, y, w); break;
    case TOOL_GROUND: list(x, y, w, s_map_b - y - 2 * U, kind_row(-1, 0, 0, 0), 12 * U, kind_row); break;
    case TOOL_OBJECTS: objects_panel(x, y, w); break;
    case TOOL_ZONES: zones_panel(x, y, w); break;
    case TOOL_START:
        text(x, y, WHITE, "Click where the");
        text(x, y + 9 * U, WHITE, "stage starts.");
        text(x, y + 22 * U, GREY, "Now %d, %d", s_now->header.startX, s_now->header.startY);
        break;
    }
}

static void draw_ask(void) {
    int w = 220 * U, h = 50 * U, x = (s_w - w) / 2, y = (s_h - h) / 2, i;
    static const char *const names[3] = { "Save", "Don't save", "Cancel" };
    box(0, 0, s_w, s_h, 0x00000090);
    box(x, y, w, h, 0x202030FF);
    frame(x, y, w, h, U, LINE);
    text(x + 8 * U, y + 9 * U, WHITE, "%s stage %d has changes.", s_now->id, s_now->stage);
    for (i = 0; i < 3; i++) {
        int bx = x + (8 + 70 * i) * U, by = y + 28 * U, hot = in.x >= bx && in.x < bx + 66 * U && in.y >= by && in.y < by + 13 * U;
        if (!button_raw(bx, by, 66 * U, 13 * U, 0, hot, names[i])) continue;
        if (i == 0) save();
        if (i == 0 && dirty()) i = 2;           /* it did not work */
        if (i == 2) { s_ask = 0; return; }
        s_saved = s_rev;
        if (s_ask == 1) open_stage(s_ask_level, s_ask_stage);
        else s_quit = 1;
        s_ask = 0;
        return;
    }
}

/* ---- working on the map --------------------------------------------------- */

static void paint_stamp(int col, int row, int startCol, int startRow) {
    StageLayer *l = &s_now->layers[s_layer];
    int x, y;
    for (y = 0; y < s_stamp.h; y++) for (x = 0; x < s_stamp.w; x++) {
        int c = col + x, r = row + y, i;
        if (c < 0 || r < 0 || c >= l->r || r >= l->b) continue;
        /* Kept in step with where the stroke began, so a pattern joins up. */
        i = wrap(r - startRow, s_stamp.h) * s_stamp.w + wrap(c - startCol, s_stamp.w);
        s_now->cells[s_layer][r * l->r + c] = s_stamp.cell[i];
        if (s_with_ground && moves_with_map(s_layer) && (s_stamp.kinds || !s_stamp.cell[i])) {
            stage_set_kind(s_now, c + l->l, r + l->t, s_stamp.kinds ? s_stamp.kind[i] : 0);
        }
    }
}

static void use_map(void) {
    static int drag, dx, dy, startCol, startRow, pushed, moved, panX, panY, resize;
    double wx = s_x + in.x / s_zoom, wy = s_y + (in.y - s_map_t) / s_zoom;
    int here = !s_ask && in.x < s_map_w && in.y >= s_map_t && in.y < s_map_b;
    int tx = (int)floor(wx / TILE), ty = (int)floor(wy / TILE), col, row;
    int space = SDL_GetKeyboardState(NULL)[SDL_SCANCODE_SPACE];
    enum { NONE, PAN, PAINT, PICK, MOVE, KIND };

    if (here && in.wheel) {
        static const double steps[] = { 0.25, 0.5, 1, 1.5, 2, 3, 4, 6, 8 };
        int i, n = 0;
        for (i = 0; i < 9; i++) if (fabs(steps[i] - s_zoom) < fabs(steps[n] - s_zoom)) n = i;
        s_zoom = steps[(int)limit(n + (in.wheel > 0 ? 1 : -1), 0, 8)];
        s_x = wx - in.x / s_zoom;
        s_y = wy - (in.y - s_map_t) / s_zoom;
    }
    if (drag == NONE && here && (in.middle || (space && in.left))) { drag = PAN; panX = in.x; panY = in.y; }
    if (drag == PAN) {
        s_x -= (in.x - panX) / s_zoom;
        s_y -= (in.y - panY) / s_zoom;
        panX = in.x;
        panY = in.y;
        if (!in.middle && !in.left) drag = NONE;
        return;
    }
    if (s_used) return;

    switch (s_tool) {
    case TOOL_TILES: {
        const StageLayer *l = &s_now->layers[s_layer];
        double sx, sy;
        layer_shift(s_layer, &sx, &sy);
        cell_at(s_layer, wx, wy, &col, &row);
        if (drag == NONE && here && in.click) {
            if (!layer_shown(s_layer)) { note("This layer is hidden"); break; }
            drag = PAINT;
            change();
            startCol = col;
            startRow = row;
        } else if (drag == NONE && here && in.rclick) {
            drag = PICK;
            startCol = col;
            startRow = row;
        }
        if (drag == PAINT) paint_stamp(col, row, startCol, startRow);
        if (here || drag) {                     /* what would be painted or picked */
            int c = drag == PICK && startCol < col ? startCol : col, r = drag == PICK && startRow < row ? startRow : row;
            int w = drag == PICK ? abs(startCol - col) + 1 : s_stamp.w, h = drag == PICK ? abs(startRow - row) + 1 : s_stamp.h;
            double x0 = (floor((wx - sx) / TILE) + c - col) * TILE + sx, y0 = (floor((wy - sy) / TILE) + r - row) * TILE + sy;
            int x, y;
            if (drag == NONE) {
                tiles_on(l->kind == 1);
                glBegin(GL_QUADS);
                for (y = 0; y < h; y++) for (x = 0; x < w; x++) {
                    int cell = s_stamp.cell[y * w + x];
                    const U8 *t = l->colours[cell >> 12];
                    if (!(cell & TILE_BITS)) continue;
                    glColor3ub(t[0], t[1], t[2]);
                    tile_quad(cell, to_x(x0 + x * TILE), to_y(y0 + y * TILE), TILE * s_zoom);
                }
                glEnd();
                tiles_off();
            }
            frame(to_x(x0), to_y(y0), w * TILE * s_zoom, h * TILE * s_zoom, U, drag == PICK ? GREEN : YELLOW);
            if (drag == PICK && !in.right) {
                s_stamp.w = w < STAMP ? w : STAMP;
                s_stamp.h = h < STAMP ? h : STAMP;
                s_stamp.kinds = moves_with_map(s_layer);
                for (y = 0; y < s_stamp.h; y++) for (x = 0; x < s_stamp.w; x++) {
                    int cx = c + x, cy = r + y, in_it = cx >= 0 && cy >= 0 && cx < l->r && cy < l->b;
                    s_stamp.cell[y * s_stamp.w + x] = in_it ? s_now->cells[s_layer][cy * l->r + cx] : 0;
                    s_stamp.kind[y * s_stamp.w + x] = (U8)stage_kind_at(s_now, cx + l->l, cy + l->t);
                }
                s_tint = s_stamp.cell[0] >> 12;
                drag = NONE;
            }
        }
        break;
    }
    case TOOL_GROUND:
        if (drag == NONE && here && in.click) { drag = KIND; change(); }
        if (here && in.rclick) s_kind = stage_kind_at(s_now, tx, ty);
        if (drag == KIND) stage_set_kind(s_now, tx, ty, s_kind);
        if (here) frame(to_x(tx * TILE), to_y(ty * TILE), TILE * s_zoom, TILE * s_zoom, U, YELLOW);
        break;
    case TOOL_OBJECTS:
        if (here && in.rclick) s_add = -1;
        if (s_add >= 0) {
            const Picture *p = picture(g_objectKinds[s_add].sprite);
            int x = in.shift ? (int)wx : ((int)wx & ~7), y = in.shift ? (int)wy : ((int)wy | 15);
            if (!here) break;
            if (p->w) draw_picture(p, to_x(x + p->x), to_y(y + p->y), p->w * s_zoom, p->h * s_zoom, 0xFFFFFFA0);
            if (in.click) { change(); place_new(&g_objectKinds[s_add], x, y); }
            break;
        }
        if (here && in.click) {
            s_object = object_at(wx, wy);
            if (s_object >= 0) {
                drag = MOVE;
                pushed = moved = 0;
                dx = s_now->objects[s_object].x - (int)wx;
                dy = s_now->objects[s_object].y - (int)wy;
                panX = in.x;
                panY = in.y;
            }
        }
        if (drag == MOVE && s_object >= 0) {
            int x = (int)wx + dx, y = (int)wy + dy;
            if (abs(in.x - panX) + abs(in.y - panY) > 3) moved = 1;
            if (in.ctrl) { x = x & ~7; y = y | 15; }
            if (moved && (x != s_now->objects[s_object].x || y != s_now->objects[s_object].y)) {
                if (!pushed) { change(); pushed = 1; }
                move_object(&s_now->objects[s_object], x, y);
            }
        }
        break;
    case TOOL_ZONES:
        if (here && in.click) {
            int was = s_zone;
            const StageZone *z = was >= 0 ? &s_now->zones[was] : NULL;
            resize = z && fabs(in.x - to_x(z->r)) <= 6 * U && fabs(in.y - to_y(z->b)) <= 6 * U;
            if (!resize) s_zone = zone_at(wx, wy);
            if (s_zone >= 0) {
                z = &s_now->zones[s_zone];
                drag = MOVE;
                pushed = 0;
                dx = (resize ? z->r : z->l) - (int)wx;
                dy = (resize ? z->b : z->t) - (int)wy;
            }
        }
        if (drag == MOVE && s_zone >= 0) {
            StageZone n = s_now->zones[s_zone], *z = &s_now->zones[s_zone];
            int x = (int)wx + dx, y = (int)wy + dy;
            if (!in.shift) { x = (x + 8) & ~15; y = (y + 8) & ~15; }
            if (resize) {
                n.r = (short)(x > n.l + 8 ? x : n.l + 8);
                n.b = (short)(y > n.t + 8 ? y : n.t + 8);
            } else {
                n.r = (short)(n.r + x - n.l); n.l = (short)x;
                n.b = (short)(n.b + y - n.t); n.t = (short)y;
            }
            if ((abs(x - (resize ? z->r : z->l)) >= 8 || abs(y - (resize ? z->b : z->t)) >= 8 || pushed) && memcmp(&n, z, sizeof(n)) != 0) {
                if (!pushed) { change(); pushed = 1; }
                *z = n;
            }
        }
        break;
    case TOOL_START:
        if (here && in.click && tx >= 0 && ty >= 0 && tx < s_now->header.width && ty < s_now->header.height) {
            change();
            s_now->header.startX = (short)tx;
            s_now->header.startY = (short)ty;
        }
        break;
    }
    if (!in.left && drag != PICK) drag = NONE;
}

static void draw_map(void) {
    int order[STAGE_LAYERS], i, j, done = 0, w = s_now->header.width * TILE, h = s_now->header.height * TILE;
    enum { OBJECTS_Z = 1000 };
    glEnable(GL_SCISSOR_TEST);
    glScissor(0, s_h - s_map_b, s_map_w, s_map_b - s_map_t);
    box(0, s_map_t, s_map_w, s_map_b - s_map_t, 0x0A0A10FF);
    box(to_x(0), to_y(0), w * s_zoom, h * s_zoom,
        (U32)s_now->header.back[0] << 24 | (U32)s_now->header.back[1] << 16 | (U32)s_now->header.back[2] << 8 | 255);
    for (i = 0; i < s_now->layerCount; i++) {
        for (j = i; j > 0 && s_now->layers[order[j - 1]].z > s_now->layers[i].z; j--) order[j] = order[j - 1];
        order[j] = i;
    }
    for (i = 0; i < s_now->layerCount; i++) {
        if (!done && s_now->layers[order[i]].z > OBJECTS_Z) { if (s_show_objects) draw_objects(); done = 1; }
        if (layer_shown(order[i])) draw_layer(order[i]);
    }
    if (!done && s_show_objects) draw_objects();
    if (s_tool == TOOL_GROUND) draw_ground(0x90);
    else if (s_show_ground) draw_ground(0x50);
    if (s_tool == TOOL_ZONES) draw_zones();
    if (s_show_grid && s_zoom >= 1) {
        for (i = (int)(s_x / TILE) * TILE; i < s_x + s_map_w / s_zoom; i += TILE) box(to_x(i), s_map_t, 1, s_h, 0xFFFFFF20);
        for (i = (int)(s_y / TILE) * TILE; i < s_y + s_h / s_zoom; i += TILE) box(0, to_y(i), s_map_w, 1, 0xFFFFFF20);
    }
    {
        double x = to_x(s_now->header.startX * TILE), y = to_y(s_now->header.startY * TILE);
        box(x, y, TILE * s_zoom, TILE * s_zoom, 0x30FF6060);
        frame(x, y, TILE * s_zoom, TILE * s_zoom, U, GREEN);
        text((int)x, (int)y - 9 * U, GREEN, "START");
    }
    frame(to_x(0) - 1, to_y(0) - 1, w * s_zoom + 2, h * s_zoom + 2, 1, GREY);
    use_map();
    glDisable(GL_SCISSOR_TEST);
}

static void draw_foot(void) {
    double wx = s_x + in.x / s_zoom, wy = s_y + (in.y - s_map_t) / s_zoom;
    int here = in.x < s_map_w && in.y >= s_map_t && in.y < s_map_b;
    static const char *const help[TOOLS] = {
        "Left paints, right (drag) picks up. G ground, H things, L lines",
        "Left paints, right picks up",
        "Click to choose, drag to move (Ctrl: grid). Del, Ctrl+D",
        "Drag to move, the yellow corner for the size (Shift: no grid)",
        "Click where the stage starts",
    };
    box(0, s_map_b, s_map_w, s_h - s_map_b, DARK);
    if ((int)(s_note_until - SDL_GetTicks()) > 0) {
        text(3 * U, s_map_b + 2 * U, YELLOW, "%s", s_note);
    } else if (here) {
        text(3 * U, s_map_b + 2 * U, WHITE, "%d,%d tile %d,%d  %s", (int)floor(wx), (int)floor(wy), (int)floor(wx / TILE), (int)floor(wy / TILE),
             kind_name(stage_kind_at(s_now, (int)floor(wx / TILE), (int)floor(wy / TILE))));
    }
    text(3 * U, s_map_b + 12 * U, GREY, "%s", help[s_tool]);
}

/* ---- keys ----------------------------------------------------------------- */

static void key_down(SDL_Keycode key, int mod) {
    int ctrl = (mod & KMOD_CTRL) != 0, shift = (mod & KMOD_SHIFT) != 0;
    if (s_ask) {
        if (key == SDLK_ESCAPE) s_ask = 0;
        return;
    }
    if (ctrl) {
        switch (key) {
        case SDLK_z: step_back(shift); break;
        case SDLK_y: step_back(1); break;
        case SDLK_s: save(); break;
        case SDLK_d:
            if (s_tool == TOOL_OBJECTS && s_object >= 0) {
                StageObject o = s_now->objects[s_object];
                change();
                move_object(&o, o.x + 16, o.y);
                add_object(&o);
            }
            break;
        case SDLK_q:
            if (dirty()) s_ask = 2;
            else s_quit = 1;
            break;
        }
        return;
    }
    switch (key) {
    case SDLK_1: case SDLK_2: case SDLK_3: case SDLK_4: case SDLK_5: s_tool = key - SDLK_1; s_add = -1; break;
    case SDLK_g: s_show_ground = !s_show_ground; break;
    case SDLK_h: s_show_objects = !s_show_objects; break;
    case SDLK_l: s_show_grid = !s_show_grid; break;
    case SDLK_e:
        s_stamp.w = s_stamp.h = 1;
        s_stamp.cell[0] = 0;
        s_stamp.kinds = 0;
        break;
    case SDLK_HOME: look_at(s_now->header.startX * TILE, s_now->header.startY * TILE); break;
    case SDLK_DELETE: case SDLK_BACKSPACE:
        if (s_tool == TOOL_OBJECTS && s_object >= 0) { change(); remove_object(s_object); }
        else if (s_tool == TOOL_ZONES && s_zone >= 0) { change(); remove_zone(s_zone); }
        break;
    case SDLK_ESCAPE:
        if (s_add >= 0) s_add = -1;
        else s_leave = 1;
        break;
    case SDLK_F8: s_leave = 1; break;
    case SDLK_F5: s_leave = 2; break;
    case SDLK_F6: s_leave = 3; break;
    case SDLK_F11: port_window_toggle_fullscreen(); SDL_ShowCursor(SDL_ENABLE); break;
    }
}

/* Test input: a line a picture. "move X Y", "down B", "up B" (1 left, 3 right),
 * "wheel N", "key NAME [ctrl]", "shot FILE", "wait". At the end it goes on as
 * with F8; "quit" ends the program. */
static FILE *s_script;
static char s_shot[300];
static int s_script_wheel;
static void read_script(void) {
    char line[400], word[300];
    SDL_Event e;
    int a, b;
    if (!s_script) return;
    if (!fgets(line, sizeof(line), s_script)) {
        fclose(s_script);
        s_script = NULL;
        s_leave = 1;
        return;
    }
    memset(&e, 0, sizeof(e));
    if (sscanf(line, "move %d %d", &a, &b) == 2) {
        in.x = a; in.y = b;
    } else if (sscanf(line, "down %d", &a) == 1 || sscanf(line, "up %d", &b) == 1) {
        e.type = line[0] == 'd' ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
        e.button.button = (Uint8)(line[0] == 'd' ? a : b);
        e.button.x = -1;
        SDL_PushEvent(&e);
    } else if (sscanf(line, "wheel %d", &a) == 1) {
        s_script_wheel = a;
    } else if (sscanf(line, "key %299s", word) == 1) {
        key_down(SDL_GetKeyFromName(word), strstr(line, " ctrl") ? KMOD_CTRL : 0);
    } else if (sscanf(line, "shot %299s", word) == 1) {
        strcpy(s_shot, word);
    } else if (strncmp(line, "quit", 4) == 0) {
        s_quit = 1;
    }
}
static void take_shot(void) {
    U8 *px = malloc((size_t)(s_w * s_h * 3));
    FILE *f = fopen(s_shot, "wb");
    int y;
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, s_w, s_h, GL_RGB, GL_UNSIGNED_BYTE, px);
    if (f) {
        fprintf(f, "P6\n%d %d\n255\n", s_w, s_h);
        for (y = s_h - 1; y >= 0; y--) fwrite(px + y * s_w * 3, 3, (size_t)s_w, f);
        fclose(f);
    }
    free(px);
    s_shot[0] = 0;
}

static void read_events(void) {
    SDL_Event e;
    int ww, wh, wait = s_script ? 0 : 15;
    SDL_Window *window = SDL_GL_GetCurrentWindow();
    in.click = in.rclick = in.up = 0;
    in.wheel = s_script_wheel;
    s_script_wheel = 0;
    SDL_GetWindowSize(window, &ww, &wh);
    while (SDL_WaitEventTimeout(&e, wait)) {
        wait = 0;
        switch (e.type) {
        case SDL_QUIT: if (dirty()) s_ask = 2; else s_quit = 1; break;
        case SDL_KEYDOWN: key_down(e.key.keysym.sym, e.key.keysym.mod); break;
        case SDL_MOUSEMOTION:
            if (s_script) break;
            in.x = ww ? e.motion.x * s_w / ww : e.motion.x;
            in.y = wh ? e.motion.y * s_h / wh : e.motion.y;
            break;
        case SDL_MOUSEWHEEL: in.wheel += e.wheel.y; break;
        case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP: {
            int on = e.type == SDL_MOUSEBUTTONDOWN;
            if (e.button.button == SDL_BUTTON_LEFT) { in.left = on; in.click = on; in.up = !on; }
            if (e.button.button == SDL_BUTTON_RIGHT) { in.right = on; in.rclick = on; }
            if (e.button.button == SDL_BUTTON_MIDDLE) in.middle = on;
            goto enough;                        /* one press or release a picture */
        }
        }
    }
enough:
    in.shift = (SDL_GetModState() & KMOD_SHIFT) != 0;
    in.ctrl = (SDL_GetModState() & KMOD_CTRL) != 0;
}

/* The arrow keys and WASD move the map. */
static void scroll_keys(void) {
    const Uint8 *key = SDL_GetKeyboardState(NULL);
    static unsigned last;
    unsigned now = SDL_GetTicks();
    double by = (now - last > 100 ? 16 : now - last) * (key[SDL_SCANCODE_LSHIFT] ? 1.8 : 0.7) / s_zoom;
    last = now;
    if (in.ctrl || s_ask) return;
    if (key[SDL_SCANCODE_LEFT] || key[SDL_SCANCODE_A]) s_x -= by;
    if (key[SDL_SCANCODE_RIGHT] || key[SDL_SCANCODE_D]) s_x += by;
    if (key[SDL_SCANCODE_UP] || key[SDL_SCANCODE_W]) s_y -= by;
    if (key[SDL_SCANCODE_DOWN] || key[SDL_SCANCODE_S]) s_y += by;
}

static void set_sizes(void) {
    U = s_h < 500 || s_w < 640 ? 1 : s_h < 1300 || s_w < 1500 ? 2 : 3;
    s_map_w = s_w - 118 * U;
    s_map_t = 28 * U;
    s_map_b = s_h - 22 * U;
}

/* The game's window can be too small to work in. */
static int s_old_w, s_old_h;
static void grow_window(void) {
    SDL_Window *window = SDL_GL_GetCurrentWindow();
    SDL_Rect room;
    int w, h, x, y;
    s_old_w = 0;
    if (!window || SDL_GetWindowFlags(window) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED)) return;
    SDL_GetWindowSize(window, &w, &h);
    if (w >= 1200 && h >= 700) return;
    if (SDL_GetDisplayUsableBounds(SDL_GetWindowDisplayIndex(window), &room) != 0) { room.x = room.y = 0; room.w = 1366; room.h = 768; }
    s_old_w = w;
    s_old_h = h;
    if (w < 1280) w = room.w < 1340 ? room.w - 60 : 1280;
    if (h < 800) h = room.h < 880 ? room.h - 80 : 800;
    SDL_SetWindowSize(window, w, h);
    SDL_GetWindowPosition(window, &x, &y);      /* keep all of it on the desktop */
    if (x + w > room.x + room.w) x = room.x + room.w - w - 10;
    if (y + h > room.y + room.h) y = room.y + room.h - h - 10;
    SDL_SetWindowPosition(window, x, y);
}
static void shrink_window(void) {
    SDL_Window *window = SDL_GL_GetCurrentWindow();
    if (s_old_w && !(SDL_GetWindowFlags(window) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED))) SDL_SetWindowSize(window, s_old_w, s_old_h);
}

void port_editor_run(void) {
    char id[8];
    int stage, x, y, i, level = -1, cursor = SDL_ShowCursor(SDL_QUERY);
    const char *script = getenv("PORT_EDIT_SCRIPT");

    if (!port_editor_where(id, &stage, &x, &y)) {
        strcpy(id, "PHRO");
        stage = 1;
        x = y = -1;
    }
    if (!s_level_count) s_level_count = stage_levels(s_levels, 32);
    for (i = 0; i < s_level_count; i++) if (strcmp(s_levels[i].id, id) == 0) level = i;
    if (level < 0) return;
    grow_window();
    if (!port_gpu_direct_begin(&s_w, &s_h)) return;
    set_sizes();
    port_spu_set_paused(1);
    SDL_ShowCursor(SDL_ENABLE);
    if (script) s_script = fopen(script, "r");
    if (!s_now || s_disc->level != level || s_disc->stage != stage) {
        if (dirty()) {                          /* the game went on to another stage */
            port_editor_rescue();
            note("The changes to %s-%d are in its .unsaved.txt", s_now->id, s_now->stage);
        }
        if (!open_stage(level, stage)) {
            port_gpu_direct_end();
            shrink_window();
            port_spu_set_paused(0);
            return;
        }
        s_played = s_rev;
    }
    if (x >= 0) look_at(x, y);
    s_leave = s_quit = s_ask = 0;
    memset(&in, 0, sizeof(in));
    port_gpu_direct_end();

    while (!s_leave && !s_quit) {
        read_script();
        read_events();
        if (s_leave || s_quit || !port_gpu_direct_begin(&s_w, &s_h)) break;
        set_sizes();
        scroll_keys();
        s_used = 0;
        /* The panels take their clicks before the map does. */
        if (in.click && (in.x >= s_map_w || in.y < s_map_t || in.y >= s_map_b)) s_used = 1;
        draw_map();
        draw_panel();
        draw_bar();
        draw_foot();
        if (s_ask) draw_ask();
        if (s_shot[0]) take_shot();
        port_gpu_direct_end();
        SDL_GL_SwapWindow(SDL_GL_GetCurrentWindow());
    }

    SDL_ShowCursor(cursor);
    shrink_window();
    if (s_quit) {
        port_pad_request_quit();
        return;
    }
    port_spu_set_paused(port_pad_paused());
    if (s_leave == 1 && s_played == s_rev) return;      /* nothing changed: the game goes on */
    x = y = -1;
    if (s_leave == 2) {                         /* at the mouse, or in the middle of the map */
        int here = in.x < s_map_w && in.y >= s_map_t && in.y < s_map_b;
        x = (int)limit((s_x + (here ? in.x : s_map_w / 2) / s_zoom) / TILE, 0, s_now->header.width - 1);
        y = (int)limit((s_y + (here ? in.y - s_map_t : (s_map_b - s_map_t) / 2) / s_zoom) / TILE, 0, s_now->header.height - 1);
    }
    stage_set_live(s_now, x, y);
    s_played = s_rev;
    port_editor_start(s_levels[s_disc->level].number, s_disc->stage);
}

#else
void port_editor_run(void) {}
void port_editor_rescue(void) {}
#endif
