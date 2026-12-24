/*
 * Water instead of the game's flat reflections. See include/water.h.
 *
 * @symbol _vt.5Water Water_vtable
 * @symbol Draw__5Water Water_Draw
 * @symbol _vt.9WaterFall WaterFall_vtable
 * @symbol Draw__9WaterFall WaterFall_Draw
 * @symbol _vt.4Lake Lake_vtable
 * @symbol Draw__4Lake Lake_Draw
 */
#include "game.hh"
#include "effects.hh"
#include "player.hh"
#include "screen.hh"
#include "surface.h"
#include "view.h"
#include "water.h"

/* ---- what the game mirrors itself ------------------------------------------ */

/* Two packets for each buffer's turn; they are not on the game's heap. */
static SurfacePacket packets[2];
static u8 drawn;                        /* there is water in this step already */

static void Surface(s32 kind, s32 top, s32 height, s32 line, s32 high, u8 *tint, u8 red, u8 green, u8 blue, s32 glow) {
    if (drawn) return;                  /* the pieces next to it are the same water */
    drawn = 1;
    SurfacePacket *p = &packets[SCREEN->buffer];
    SetSurface(p);
    p->x = -g_viewMargin;
    p->w = 320 + 2 * g_viewMargin;
    p->y = top;
    p->h = height;
    p->line = line;
    p->high = high;
    p->tint[0] = tint[0];
    p->tint[1] = tint[1];
    p->tint[2] = tint[2];
    p->light[0] = red;
    p->light[1] = green;
    p->light[2] = blue;
    p->table = water_sim_table();
    p->glow = glow / 256.0f;
    ADD(p);
    water_sim_place(kind, g_pGameState->camX + p->x, g_pGameState->camY + top, p->w, height);
}

/* A mesh that is upside down. */
struct Water : WarpedGrid {
    Water(s16 z, void *mesh, u16 n) : WarpedGrid(z, mesh, n) { }
    void Draw();
};
void Water::Draw() {
    if (!water_wanted()) {
        WarpedGrid::Draw();
        return;
    }
    if (!visible) return;
    s32 far = corners[2 + cols + 1].y, near = corners[2].y;     /* of the mirrored picture's bottom and top */
    u8 tint[3];
    tint[0] = shaded ? r : 0x80;
    tint[1] = shaded ? g : 0x80;
    tint[2] = shaded ? b : 0x80;
    if (g_pGameState->level.Level() == 4) Surface(WATER_SLUDGE, drawY + far, near - far, drawY + height, height, tint, 200, 150, 60, 0);
    else Surface(WATER_GOO, drawY + far, near - far, drawY + height, height, tint, 170, 80, 50, 0);
}

/* Any other mesh: what falls down, and may end in the water. */
struct WaterFall : WarpedGrid {
    WaterFall(s16 z, void *mesh, u16 n) : WarpedGrid(z, mesh, n) { }
    void Draw();
    void DrawFine();
};
/* The same corners, with a curve through them instead of flat pieces: the lava lamp
 * in the 1970's and the slime falls. A net belongs to one of them as long as it is drawn. */
enum { NETS = 6, FINE = 6, MOST = 9 * FINE + 1 };
static struct { void *of; u32 used; MeshPacket packets[2]; MeshPoint points[2][MOST * MOST]; } nets[NETS];

/* A curve through b and c, at t of the way between them (Catmull and Rom). */
static float Curve(float a, float b, float c, float d, float t) {
    return b + 0.5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
}

/* Along an edge the next corner that is not there is as far on as the last one. */
static float At(Point *p, s32 wide, s32 high, s32 i, s32 j, u8 down) {
    if (i < 0) return 2 * At(p, wide, high, 0, j, down) - At(p, wide, high, 1, j, down);
    if (i >= wide) return 2 * At(p, wide, high, wide - 1, j, down) - At(p, wide, high, wide - 2, j, down);
    if (j < 0) return 2 * At(p, wide, high, i, 0, down) - At(p, wide, high, i, 1, down);
    if (j >= high) return 2 * At(p, wide, high, i, high - 1, down) - At(p, wide, high, i, high - 2, down);
    return down ? p[j * wide + i].y : p[j * wide + i].x;
}

void WaterFall::DrawFine() {
    s32 n = -1, u, v;
    for (s32 i = 0; i < NETS; i++) if (nets[i].of == this) n = i;
    for (s32 i = 0; i < NETS && n < 0; i++) if (!nets[i].of || g_pGameState->frame - nets[i].used > 2) n = i;
    if (n < 0 || !ownsVram || !visible || !width || !height || cols > 9 || rows > 9) {
        WarpedGrid::Draw();
        return;
    }
    nets[n].of = this;
    nets[n].used = g_pGameState->frame;
    u8 buffer = SCREEN->buffer;
    MeshPoint *to = nets[n].points[buffer];
    s32 across = cols * FINE + 1, down = rows * FINE + 1, cellW = (width - 1) / cols, cellH = (height - 1) / rows;
    for (v = 0; v < down; v++) for (u = 0; u < across; u++, to++) {
        s32 i = u / FINE, j = v / FINE;
        float a = (u - i * FINE) / (float)FINE, d = (v - j * FINE) / (float)FINE, at[2];
        for (s32 way = 0; way < 2; way++) {
            float row[4];
            for (s32 k = 0; k < 4; k++) {
                row[k] = Curve(At(corners + 2, cols + 1, rows + 1, i - 1, j + k - 1, way), At(corners + 2, cols + 1, rows + 1, i, j + k - 1, way),
                               At(corners + 2, cols + 1, rows + 1, i + 1, j + k - 1, way), At(corners + 2, cols + 1, rows + 1, i + 2, j + k - 1, way), a);
            }
            at[way] = Curve(row[0], row[1], row[2], row[3], d);
        }
        to->x = drawX + at[0];
        to->y = drawY + at[1];
        to->u = texU + cellW * (u / (float)FINE);
        to->v = texV + cellH * (v / (float)FINE);
    }
    MeshPacket *p = &nets[n].packets[buffer];
    SetMesh(p, !shaded, seeThrough || ghost);
    p->r = r;
    p->g = g;
    p->b = b;
    p->tpage = tpage;
    p->cols = across;
    p->rows = down;
    p->points = nets[n].points[buffer];
    ADD(p);
    /* Now the copy, which comes before it, without the flat pieces. */
    u8 pieces = count;
    count = 0;
    WarpedGrid::Draw();
    count = pieces;
}
void WaterFall::Draw() {
    if (smooth_bends()) DrawFine();
    else WarpedGrid::Draw();
    if (!water_wanted() || !visible) return;
    GameState *g = g_pGameState;
    Point *end = &corners[2 + (cols + 1) * rows];
    s32 l = drawX + end[0].x, right = drawX + end[cols].x, y = g->camY + drawY + end[0].y;
    s32 top = water_top();
    if (top < 0 || y < top - 24 || y > top + 64) return;
    if (right < l) { s32 swap = l; l = right; right = swap; }
    /* It never falls evenly. */
    s32 at = (g->frame * 37 + drawX) % (right - l + 1);
    water_push(g->camX + l + at, y, 6, (g->frame & 3) ? 0.25f : 0.7f);
}

/* ---- where it is only painted ------------------------------------------------ */

/* The lake behind the Monkey Shrines at night: a layer that slides, in cycled colours. */
struct Lake : Drawable {
    Lake() : Drawable(560) { visible = 0; }     /* that layer is at 550, the next one at 750 */
    void Draw();
};
void Lake::Draw() {
    GameState *g = g_pGameState;
    if (!water_wanted() || g->level.Level() != 3 || g->level.Stage() != 2) return;
    u8 tint[3];
    tint[0] = 0x90; tint[1] = 0x80; tint[2] = 0xA8;
    Surface(WATER_LAKE, drawY, 32, drawY, 100, tint, 130, 70, 215, 190);
}
extern "C" {
void Water_Draw(void *);
void WaterFall_Draw(void *);
void Lake_Draw(void *);
void WarpedGrid_dtor(void *, int);
PsxVtableEntry Water_vtable[] = { { 0, 0, 0 }, { 0, 0, (void *)Water_Draw }, { 0, 0, (void *)WarpedGrid_dtor } };
PsxVtableEntry WaterFall_vtable[] = { { 0, 0, 0 }, { 0, 0, (void *)WaterFall_Draw }, { 0, 0, (void *)WarpedGrid_dtor } };
PsxVtableEntry Lake_vtable[] = { { 0, 0, 0 }, { 0, 0, (void *)Lake_Draw } };
}

extern "C" void *water_grid(int z, void *mesh, int n) {
    Mesh *m = (Mesh *)mesh;
    Point *corner = (Point *)mesh + 2;
    if (m->cols == 2 && m->rows == 2 && corner[0].y > corner[2].y) return new Water(z, mesh, n);
    return new WaterFall(z, mesh, n);
}

static Lake lake;

static u8 InList(World *w, Drawable *d) {
    for (DrawNode *n = w->drawing; n; n = n->next) if (n->item == d) return 1;
    return 0;
}

/* ---- everything that moves near it ------------------------------------------- */

enum { BODIES = 48 };
static struct { Entity *of; s16 x, y, fall; u8 seen; } bodies[BODIES];

static void Body(Entity *e, s32 top) {
    s32 i, free = -1;
    s16 x = e->WorldX(), y = e->WorldY();
    for (i = 0; i < BODIES && bodies[i].of != e; i++) if (!bodies[i].of) free = i;
    if (i == BODIES) {
        if (free < 0) return;
        i = free;
        bodies[i].of = e;
        bodies[i].x = x;
        bodies[i].y = y;
        bodies[i].fall = 0;
    }
    s32 dx = x - bodies[i].x, dy = y - bodies[i].y, fall = bodies[i].fall;
    bodies[i].x = x;
    bodies[i].y = y;
    bodies[i].fall = dy;
    bodies[i].seen = 1;
    if (dx > 40 || dx < -40 || dy > 40 || dy < -40) return;     /* put somewhere else */
    if (y < top - 28 || y > top + 60) return;
    s32 wide = e->bx1 - e->bx0;
    if (wide < 0) wide = -wide;
    if (wide < 12) wide = 12;
    if (wide > 90) wide = 90;
    float heavy = wide > 50 ? 2.0f : 1.0f;
    if (y >= top && y - dy < top && dy > 1) water_push(x, y, wide, heavy * (2 + dy * 0.5f));  /* in it goes */
    else if (fall > 2 && dy <= 0) water_push(x, y, wide, heavy * (1 + fall * 0.35f));          /* it has landed */
    else if (dx && ((g_pGameState->frame + i) & 7) == 0) water_push(x, y, wide / 2, heavy * 0.7f);   /* steps */
}

extern "C" void water_bodies(void) {
    GameState *g = g_pGameState;
    drawn = 0;
    if (!g || !g->level.tileHeader || !g->subject || (g->level.Flags() & (LEVEL_MENU | LEVEL_RESULTS))) return;
    if (g->level.Level() == 3 && g->level.Stage() == 2) {
        if (!InList(g, &lake)) g->AddDrawing(&lake);
        lake.drawY = 176 - g->camY / 4;                         /* as its layer */
        lake.visible = 1;
    }
    s32 top = water_top();
    if (top < 0) return;
    for (s32 i = 0; i < BODIES; i++) bodies[i].seen = 0;
    if (g->player) Body(g->player, top);
    for (SolidNode *n = g->solids; n; n = n->next) if (n->item != g->player) Body(n->item, top);
    for (s32 i = 0; i < BODIES; i++) if (!bodies[i].seen) bodies[i].of = 0;
}
