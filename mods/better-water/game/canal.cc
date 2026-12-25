/*
 * Finn, the water in the canals, and what floats in it. See include/canal.h.
 *
 * @symbol _vt.5Canal Canal_vtable
 * @symbol Draw__5Canal Canal_Draw
 */
#include "game.hh"
#include "vehicle.hh"
#include "pickup.hh"
#include "enemy.hh"
#include "screen.hh"
#include "surface.h"
#include "view.h"
#include "canal.h"

/* ---- the net ----------------------------------------------------------------- */

enum { STEP = CANAL_CELL };
enum { WIDE = 540, HIGH = 300 };
struct Net { NetPoint points[WIDE * HIGH]; u32 index[WIDE * HIGH * 6]; };
static Net nets[2];
static NetPacket packets[2];
static u8 *mask;                        /* one for each pixel of the level: 0 = wall */
static s32 maskLeft, maskTop, maskW, maskH, maskNumber;

struct Canal : Drawable {
    Canal() : Drawable(600) { visible = 0; }    /* after the walls (250), before the ground (750) */
    void Draw();
};

void Canal::Draw() {
    GameState *g = g_pGameState;
    if (!canal_wanted() || !canal_there() || !(g->level.Flags() & LEVEL_GLIDE)) return;
    u8 buffer = SCREEN->buffer;
    Net *net = &nets[buffer];
    s32 halfW = (160 + g_viewMargin) * 21 / 20 + 40, halfH = (120 + g_viewMarginY) * 21 / 20 + 40;
    s32 left = ((g->camX + 160 - halfW) & ~(STEP - 1)), top = ((g->camY + 120 - halfH) & ~(STEP - 1));
    s32 across = 2 * halfW / STEP + 1, down = 2 * halfH / STEP + 1, count;
    if (across > WIDE) across = WIDE;
    if (down > HIGH) down = HIGH;
    count = canal_net(net->points, net->index, left, top, across, down, g->camX + 160, g->camY + 120);
    NetPacket *p = &packets[buffer];
    SetNet(p);
    p->points = net->points;
    p->index = net->index;
    p->count = count;
    p->map = mask;
    p->mapW = maskW;
    p->mapH = maskH;
    p->mapNumber = maskNumber;
    ADD(p);
}

extern "C" {
void Canal_Draw(void *);
void WarpedGrid_dtor(void *, int);
PsxVtableEntry Canal_vtable[] = { { 0, 0, 0 }, { 0, 0, (void *)Canal_Draw } };
}
static Canal canal;

/* ---- where it is --------------------------------------------------------------- */

/* As Glide::Move and IsBouncy take them. */
static u8 Wall(u8 kind, s32 x, s32 y) {
    s32 fx = x & 0xF, fy = y & 0xF;
    switch (kind) {
    case 0xB5: return fx + fy < 0x10;
    case 0xDF: return fx + fy >= 0xF;
    case 0xDD: return fx + 0xF - fy < 0x10;
    case 0xB7: return fx + 0xF - fy >= 0xF;
    case 0xB6: case 0xDE: case 0xC9: case 0xCB:
    case 0x65: case 0xB8: case 0xB9: case 0xBA: case 0xCC: case 0xCE: case 0xE0: case 0xE1: case 0xE2: return 1;
    }
    return 0;
}

extern "C" { void *malloc(u32 size); void free(void *p); void *memset(void *, int, u32); }

/* All that Finn can get to, tile by tile and then pixel by pixel. */
static void Make(GameState *g, Entity *finn) {
    s32 w = g->attributeArea.w * 16, h = g->attributeArea.h * 16, n = 0, x, y;
    if (mask) free(mask);
    mask = 0;
    if (!g->attributes || w <= 0 || h <= 0 || w > 8192 || h > 8192) return;
    maskLeft = g->attributeArea.x * 16;
    maskTop = g->attributeArea.y * 16;
    maskW = w;
    maskH = h;
    maskNumber++;
    mask = (u8 *)malloc(w * h);
    s32 *todo = (s32 *)malloc(w * h * sizeof(s32));
    memset(mask, 0, w * h);
    x = finn->x - maskLeft;
    y = finn->y - maskTop;
    if (x >= 0 && y >= 0 && x < w && y < h) {
        todo[n++] = y * w + x;
        mask[y * w + x] = 255;
    }
    while (n) {
        s32 at = todo[--n];
        x = at % w;
        y = at / w;
        for (s32 k = 0; k < 4; k++) {
            s32 nx = x + (k == 0) - (k == 1), ny = y + (k == 2) - (k == 3);
            if (nx < 0 || ny < 0 || nx >= w || ny >= h || mask[ny * w + nx]) continue;
            if (Wall(g->attributes[(ny >> 4) * g->attributeArea.w + (nx >> 4)], nx + maskLeft, ny + maskTop)) continue;
            mask[ny * w + nx] = 255;
            todo[n++] = ny * w + nx;
        }
    }
    free(todo);
    /* The lower walls are drawn a tile below the place where he stops. */
    for (y = h - 1; y >= 16; y--) for (x = 0; x < w; x++) if (mask[(y - 16) * w + x]) mask[y * w + x] = 255;
    canal_make(mask, maskLeft, maskTop, w, h);
}

/* ---- what is in it --------------------------------------------------------------- */

enum { FLOATS = 64 };
struct Float {
    Entity *of; float x, y, vx, vy, homeX, homeY;
    s16 putX, putY; u8 seen, held;          /* held: something else moves it, or a chain does */
};
static Float floats[FLOATS];

/* Down the slope, and with the current. */
static void Force(float x, float y, float vx, float vy, float slope, float grip, float *ax, float *ay) {
    CanalPlace at;
    canal_at(x, y, &at);
    *ax = -at.slopeX * slope + (at.flowX - vx) * grip;
    *ay = -at.slopeY * slope + (at.flowY - vy) * grip;
}

static void FloatOne(Entity *e, u8 mine) {
    s32 i, free = -1;
    for (i = 0; i < FLOATS && floats[i].of != e; i++) if (!floats[i].of) free = i;
    if (i == FLOATS) {
        if (free < 0) return;
        i = free;
        floats[i].of = e;
        floats[i].x = floats[i].homeX = e->x;
        floats[i].y = floats[i].homeY = e->y;
        floats[i].vx = floats[i].vy = 0;
        floats[i].putX = e->x;
        floats[i].putY = e->y;
        floats[i].held = 1;                 /* until it has been seen to stay where it is */
        floats[i].seen = 1;
        return;
    }
    Float *f = &floats[i];
    f->seen = 1;
    float radius = mine ? 13 : 7;
    if (e->x != f->putX || e->y != f->putY) {       /* it goes its own way, and only stirs the water */
        f->vx = e->x - f->putX;
        f->vy = e->y - f->putY;
        f->x = f->putX = e->x;
        f->y = f->putY = e->y;
        f->held = 1;
        if (f->vx * f->vx + f->vy * f->vy < 64) canal_drag(f->x, f->y, f->vx, f->vy, radius + 4, 0.2f);
        return;
    }
    f->held = 0;
    float ax, ay;
    Force(f->x, f->y, f->vx, f->vy, 0.22f, mine ? 0.05f : 0.11f, &ax, &ay);
    if (mine) {                                     /* on a chain */
        ax -= (f->x - f->homeX) * 0.0016f;
        ay -= (f->y - f->homeY) * 0.0016f;
    }
    f->vx += ax;
    f->vy += ay;
    float nx = f->x + f->vx, ny = f->y + f->vy;
    if (canal_open_at(nx + (f->vx > 0 ? radius : -radius), f->y)) f->x = nx;
    else f->vx *= -0.4f;
    if (canal_open_at(f->x, ny + (f->vy > 0 ? radius : -radius))) f->y = ny;
    else f->vy *= -0.4f;
    canal_drag(f->x, f->y, f->vx, f->vy, radius + 3, mine ? 0.10f : 0.05f);
    e->x = f->putX = (s16)(f->x + 0.5f);
    e->y = f->putY = (s16)(f->y + 0.5f);
}

/* Two of them cannot be in the same place. */
static void Apart() {
    for (s32 i = 0; i < FLOATS; i++) for (s32 j = i + 1; j < FLOATS; j++) {
        Float *a = &floats[i], *b = &floats[j];
        if (!a->of || !b->of || a->held || b->held) continue;
        float dx = b->x - a->x, dy = b->y - a->y, d = dx * dx + dy * dy;
        if (d >= 196 || d < 0.01f) continue;
        float push = (196 - d) * 0.00012f;
        a->vx -= dx * push; a->vy -= dy * push;
        b->vx += dx * push; b->vy += dy * push;
    }
}

static void Swim(GameState *g, Glide *finn) {
    float vx = finn->velX / 65536.0f, vy = finn->velY / 65536.0f;
    float ax, ay, c = ccos(0x400 - finn->angle) / 4096.0f, s = -csin(0x400 - finn->angle) / 4096.0f;
    canal_drag(finn->x, finn->y, vx, vy, 20, 0.22f);
    /* His tail throws the water back, and to the side when he turns. */
    if (finn->thrusting) canal_drag(finn->x - c * 22, finn->y - s * 22, vx - c * 1.7f, vy - s * 1.7f, 12, 0.22f);
    if (finn->turn) {
        float side = finn->turn / 64.0f * 1.5f;
        canal_drag(finn->x - c * 18, finn->y - s * 18, vx + s * side, vy - c * side, 12, 0.25f);
    }
    if (!canal_push_wanted() || g->demo) return;
    /* What he does to the water himself is around him too. So it counts what comes from the
     * sides and from the front, further off than what he stirs, and not the jet behind him. */
    ax = ay = 0;
    float fx = 0, fy = 0;
    for (s32 k = -1; k <= 1; k++) {
        CanalPlace at;
        float dx = k ? -s * k : c, dy = k ? c * k : s;
        canal_at(finn->x + dx * 34, finn->y + dy * 34, &at);
        fx += at.flowX / 3;
        fy += at.flowY / 3;
        ax -= at.slopeX * 0.12f;
        ay -= at.slopeY * 0.12f;
    }
    finn->velX += (s32)((ax + fx * 0.10f) * 65536);
    finn->velY += (s32)((ay + fy * 0.10f) * 65536);
}

static u8 InList(World *w, Drawable *d) {
    for (DrawNode *n = w->drawing; n; n = n->next) if (n->item == d) return 1;
    return 0;
}

static u8 *of;
extern "C" void canal_begin(void) { of = 0; }

extern "C" void canal_frame(void) {
    static u32 last;
    static s32 stage;
    GameState *g = g_pGameState;
    if (!g || !g->level.tileHeader || !g->player || !g->attributes || !(g->level.Flags() & LEVEL_GLIDE)) {
        of = 0;
        canal_forget();
        return;
    }
    if (of != g->attributes || stage != g->level.Stage() || g->frame < last) {
        of = g->attributes;
        stage = g->level.Stage();
        for (s32 i = 0; i < FLOATS; i++) floats[i].of = 0;
        Make(g, g->player);
    } else if (g->frame == last) return;            /* the level is paused */
    last = g->frame;
    if (!canal_there()) return;
    if (!InList(g, &canal)) g->AddDrawing(&canal);
    canal.drawX = -g->camX;
    canal.drawY = -g->camY;
    canal.visible = 1;
    for (s32 i = 0; i < FLOATS; i++) floats[i].seen = 0;
    if (!g->demo) {
        for (SolidNode *n = g->solids; n; n = n->next) {
            Entity *e = n->item;
            if (e == g->player || !e->ctx) continue;
            if (e->mask == 0x20) FloatOne(e, 0);
            else if ((e->mask & 4) && e->allocSize == 900) FloatOne(e, 1);
        }
        Apart();
    }
    for (s32 i = 0; i < FLOATS; i++) if (!floats[i].seen) floats[i].of = 0;
    if (!g->levelOver) Swim(g, (Glide *)g->player);
    if (canal_trace() && g->frame % 25 == 0) {
        canal_log("Finn", g->player->x, g->player->y, ((Glide *)g->player)->velX / 65536.0f, ((Glide *)g->player)->velY / 65536.0f, 0);
        for (s32 i = 0; i < FLOATS; i++) {
            Float *f = &floats[i];
            if (f->of) canal_log(f->held ? "on its way" : f->of->mask == 0x20 ? "floats" : "mine", f->x - f->homeX, f->y - f->homeY, f->vx, f->vy, i);
        }
    }
    canal_step();
}
