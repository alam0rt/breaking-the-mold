/*
 * The light on the walls, and the shadows of those who walk. See include/clean.h.
 *
 * @symbol _vt.6Shadow Shadow_vtable
 * @symbol Draw__6Shadow Shadow_Draw
 */
#include "game.hh"
#include "effects.hh"
#include "player.hh"
#include "screen.hh"
#include "clean.h"

extern "C" void clean_piece_note(void *strip, void *packet);
extern u8 stripOffsets[];

/* ---- walls ---------------------------------------------------------------- */

static s32 Root(s32 n) {
    s32 r = 0;
    for (s32 bit = 1 << 14; bit; bit >>= 1) if ((r + bit) * (r + bit) <= n) r += bit;
    return r;
}

/* The game gives each piece one light, by how far it is from the middle of the picture,
 * and a flicker that changes every 8 steps. Here each corner gets its own, so that the
 * pieces join, and the flicker goes over from one to the next. */
static s32 LightAt(s16 x, s16 y, s32 corner) {
    s32 dx = x - 0xA0, dy = y - 0x78;
    s32 near = 0x40 - Root(dx * dx + dy * dy) * 5 / 16;
    if (near < 0) near = 0;
    s32 frame = g_pGameState->frame, step = frame >> 3, part = frame & 7;
    s32 now = stripOffsets[(step + corner) & 0xF] + stripOffsets[(step + corner + 15) & 0xF];
    s32 then = stripOffsets[(step + 1 + corner) & 0xF] + stripOffsets[(step + corner) & 0xF];
    return near + (now * (8 - part) + then * part) / 16;
}

extern "C" void clean_wall_piece(void *strip, void *packet, int i, int count, int lit, int backFar) {
    if (!clean_walls()) return;
    clean_piece_note(strip, packet);
    if (!lit) return;
    PolyGT4 *p = (PolyGT4 *)packet;
    if (backFar) {
        p->r0 = p->g0 = p->b0 = LightAt(p->x0, p->y0, i);
        p->r1 = p->g1 = p->b1 = LightAt(p->x1, p->y1, i + 1);
    } else {
        p->r2 = p->g2 = p->b2 = LightAt(p->x2, p->y2, i);
        p->r3 = p->g3 = p->b3 = LightAt(p->x3, p->y3, i + 1);
    }
}

/* ---- shadows -------------------------------------------------------------- */

enum { SHADOWS = 32, STEPS = 12, REACH = 96, DARK = 52, BEHIND = 960 };

/* The game has no use for one of these itself. */
static inline void PreparePolyG4(PolyG4 *p) { ((u8 *)&p->tag)[3] = 8; p->code = 0x38; }

/* Behind those who walk (970), before the ground (950). Where the ground is at 1050 they
 * wade in it, and it hides their feet and this.
 * One shadow: two strips along the ground, dark where they meet and nothing at the edges. It belongs to the same
 * walker as long as that lives, and has always the same packets, for smooth motion. */
struct Shadow : Drawable {
    Entity *of; u8 used;
    PolyG4 parts[2][STEPS * 2]; DrMode mode[2];
    s16 px[STEPS + 1], py[STEPS + 1]; u8 dark[STEPS + 1], deep;
    Shadow() : Drawable(BEHIND) { of = 0; used = 0; visible = 0; }
    void Draw();
};

void Shadow::Draw() {
    if (!visible) return;
    u8 b = SCREEN->buffer;
    for (s32 i = 0; i < STEPS; i++) {
        /* No ground on one side: nothing is drawn, but the packet is there. */
        u8 whole = dark[i] != 255 && dark[i + 1] != 255 && py[i] - py[i + 1] <= 10 && py[i + 1] - py[i] <= 10;
        u8 l = whole ? dark[i] : 0, r = whole ? dark[i + 1] : 0;
        s16 ly = dark[i] == 255 ? py[STEPS / 2] : py[i], ry = dark[i + 1] == 255 ? py[STEPS / 2] : py[i + 1];
        s16 top = -2, middle = deep / 4;
        for (s32 half = 0; half < 2; half++) {
            PolyG4 *p = &parts[b][i * 2 + half];
            PreparePolyG4(p);
            SetSemiTrans(p, 1);
            p->x0 = p->x2 = px[i];
            p->x1 = p->x3 = px[i + 1];
            p->y0 = ly + (half ? middle : top); p->y1 = ry + (half ? middle : top);
            p->y2 = ly + (half ? deep : middle); p->y3 = ry + (half ? deep : middle);
            p->r0 = p->g0 = p->b0 = half ? l : 0;
            p->r1 = p->g1 = p->b1 = half ? r : 0;
            p->r2 = p->g2 = p->b2 = half ? 0 : l;
            p->r3 = p->g3 = p->b3 = half ? 0 : r;
            ADD(p);
        }
    }
    SetDrawTPage(&mode[b], 0, 0, (u16)GetTPage(0, 2, 0, 0));    /* taken away from what is there */
    ADD(&mode[b]);
}

extern "C" {
void Shadow_Draw(void *);
PsxVtableEntry Shadow_vtable[] = { { 0, 0, 0 }, { 0, 0, (void *)Shadow_Draw } };
}

static Shadow shadows[SHADOWS];             /* not on the game's heap, which has no room to spare */
static u8 inList;

/* The first ground below a point, or -1. */
static s32 GroundBelow(GameState *g, s16 x, s16 feet) {
    for (s32 y = feet - 8; y < feet + REACH; y += 16) {
        u8 tile = g->TileAt(x, y);
        if (!IsSolid(tile)) continue;
        s32 top = (y | 0xF) - g->SlopeHeight(tile, x) + 1;
        if (top < feet - 14) return -1;                         /* inside of a wall */
        return top;
    }
    return -1;
}

static void PlaceOne(GameState *g, Shadow *s) {
    Entity *e = s->of;
    s16 x = e->WorldX(), y = e->WorldY();
    s32 scale = e->scaleX < 0 ? -e->scaleX : e->scaleX;
    s32 half = e == g->player ? 20 : (e->bx1 - e->bx0) / 2 + 6;
    if (half < 12) half = 12;
    if (half > 40) half = 40;
    half = half * (scale >> 8) >> 8;
    s32 middle = GroundBelow(g, x, y);
    s->visible = 0;
    if (middle < 0) return;
    s32 high = middle - y;                                      /* how far up they are */
    if (high < 0) high = 0;
    s32 most = DARK * (REACH - high) / REACH;
    if (most <= 0) return;
    half += half * high / (2 * REACH);
    s->deep = 7 * (scale >> 8) >> 8;
    if (s->deep < 4) s->deep = 4;
    for (s32 i = 0; i <= STEPS; i++) {
        s32 off = half * (2 * i - STEPS) / STEPS;
        s32 ground = GroundBelow(g, x + off, middle - 1);
        s32 far = (2 * i - STEPS) * 256 / STEPS;
        s32 left = 256 - (far * far >> 8);
        s->px[i] = x + off - g->camX;
        s->py[i] = ground - g->camY;
        s->dark[i] = ground < 0 || ground - middle > 24 ? 255 : most * left * left >> 16;
    }
    /* Less and less towards where the ground ends. */
    for (s32 i = 0; i <= STEPS; i++) {
        if (s->dark[i] == 255) continue;
        for (s32 by = 0; by < 3; by++) {
            if ((i - by >= 0 && s->dark[i - by] == 255) || (i + by <= STEPS && s->dark[i + by] == 255)) {
                s->dark[i] = s->dark[i] * (by - 1) / 3;
                break;
            }
        }
    }
    s->px[STEPS / 2] = x - g->camX;
    s->drawX = x - g->camX;
    s->drawY = middle - g->camY;
    s->visible = 1;
}

static u8 Wanted(GameState *g) {
    if (!clean_shadows() || g->demo || !g->level.tileHeader || !g->subject) return 0;
    return !(g->level.Flags() & (LEVEL_MENU | LEVEL_RESULTS | LEVEL_GLIDE | LEVEL_FINN | LEVEL_SOAR));
}

static u8 Walks(GameState *g, Entity *e) {
    if (!e->ctx || !e->ctx->visible || e->IsOffScreen()) return 0;
    if (e == g->player) return !(g->level.Flags() & LEVEL_RUNN) && !((Player *)e)->plat;
    return (e->mask & 4) && e->allocSize == 900;
}

static u8 InList(World *w, Drawable *d) {
    for (DrawNode *n = w->drawing; n; n = n->next) if (n->item == d) return 1;
    return 0;
}

/* ---- the light of a zone ----------------------------------------------------- */

/* Only the colour that is shown changes slowly; what the game remembers is as it was. */
static u8 Towards(u8 is, u8 goal) {
    s32 d = goal - is, step = d / 8;
    if (!step) step = d > 0 ? 1 : d < 0 ? -1 : 0;
    return is + step;
}

extern "C" void clean_tint_player(void *player) {
    static Entity *of;
    static u32 last;
    static u8 r, g, b;
    Player *p = (Player *)player;
    u32 now = g_pGameState->frame;
    if (!clean_tints() || of != p || now - last > 1) {      /* he is new, or had another colour */
        of = p;
        r = p->savedR;
        g = p->savedG;
        b = p->savedB;
    } else {
        r = Towards(r, p->savedR);
        g = Towards(g, p->savedG);
        b = Towards(b, p->savedB);
        p->ctx->SetColour(r, g, b);
    }
    last = now;
}

/* Enemies look for the light where they are made, and keep it. Here they look again as
 * they go, unless something else gives them their colour. */
enum { LIT = 48 };
static struct { Entity *of; u8 r, g, b, other, seen; } lit[LIT];

static void TintOne(GameState *g, Entity *e) {
    s32 i, free = -1;
    u32 zone;
    s32 value;
    u8 r, gr, b;
    SpriteContext *c = e->ctx;
    for (i = 0; i < LIT && lit[i].of != e; i++) if (!lit[i].of) free = i;
    if (i == LIT) {
        if (free < 0) return;
        i = free;
        lit[i].of = e;
        lit[i].other = 0;
    } else if (c->r != lit[i].r || c->g != lit[i].g || c->b != lit[i].b) {
        if (lit[i].other < 2) lit[i].other++;
    } else if (lit[i].other < 2 && g->FindZone(e->WorldX(), e->WorldY(), &zone, &value) && g->ZoneTint(zone, &r, &gr, &b)) {
        c->SetColour(Towards(c->r, r), Towards(c->g, gr), Towards(c->b, b));
    }
    lit[i].seen = 1;
    lit[i].r = c->r;
    lit[i].g = c->g;
    lit[i].b = c->b;
}

static void TintAll(GameState *g) {
    for (s32 i = 0; i < LIT; i++) lit[i].seen = 0;
    if (clean_tints() && !g->demo && g->level.tileHeader && g->subject) {
        for (SolidNode *n = g->solids; n; n = n->next) {
            Entity *e = n->item;
            if (e != g->player && e->ctx && (e->mask & 4) && e->allocSize == 900) TintOne(g, e);
        }
    }
    for (s32 i = 0; i < LIT; i++) if (!lit[i].seen) lit[i].of = 0;
}

extern "C" void clean_shadows_place(void *world) {
    GameState *g = (GameState *)world;
    if (g != g_pGameState) return;
    TintAll(g);
    u8 on = Wanted(g);
    if (!on && !inList) return;
    u8 there = InList(g, &shadows[0]);                          /* a new stage has a new list */
    if (!on) {
        if (there) for (s32 i = 0; i < SHADOWS; i++) g->RemoveDrawing(&shadows[i]);
        inList = 0;
        return;
    }
    if (!there) {
        for (s32 i = 0; i < SHADOWS; i++) {
            shadows[i].of = 0;
            g->AddDrawing(&shadows[i]);
        }
        inList = 1;
    }
    for (s32 i = 0; i < SHADOWS; i++) {
        shadows[i].used = 0;
        shadows[i].visible = 0;
    }
    /* Those that had one keep it. */
    for (s32 turn = 0; turn < 2; turn++) {
        SolidNode *n = g->solids;
        for (Entity *e = g->player; e; ) {
            if (Walks(g, e)) {
                Shadow *mine = 0;
                for (s32 i = 0; i < SHADOWS && !mine; i++) if (shadows[i].of == e) mine = &shadows[i];
                if (!mine && turn) for (s32 i = 0; i < SHADOWS && !mine; i++) if (!shadows[i].used) mine = &shadows[i];
                if (mine && !mine->used) {
                    mine->of = e;
                    mine->used = 1;
                    PlaceOne(g, mine);
                }
            }
            e = 0;
            while (n && !e) {
                if (n->item != g->player) e = n->item;
                n = n->next;
            }
        }
    }
    for (s32 i = 0; i < SHADOWS; i++) if (!shadows[i].used) shadows[i].of = 0;
}
