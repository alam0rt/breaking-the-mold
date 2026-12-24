/*
 * Clayballs that fall, roll, bounce and pile up, and that Klaymen throws.
 * See include/clay.h.
 *
 * A ball is a circle in level coordinates, made of a number of bits: four are
 * the ball of the game. One that hits something hard bursts into its bits, and
 * bits that touch join, up to a ball. No clay is made or lost, see CheckTotal.
 * All balls are moved together, by whichever of them comes first in a frame. Where one lies is written to its
 * spawn record, so that it is still there when the player comes back.
 *
 * It has no virtual methods of its own, so it uses the table of the ClayPickup:
 * @symbol _vt.8ClayBall D_800107F0
 */
#include "player.hh"
#include "pickup.hh"
#include "hud.hh"
#include "hud_counters.hh"
#include "resident_seqs.hh"
#include "asset_names.hh"
#include "screen.hh"
#include "clay.h"

extern "C" void *malloc(u32 size);
extern "C" float sqrtf(float v);
extern "C" float cbrtf(float v);
extern "C" float sinf(float v);
extern "C" float cosf(float v);
extern "C" char *getenv(const char *name);
extern "C" int atoi(const char *text);
extern "C" void port_log(const char *format, ...);
extern "C" void *LookupSpriteById(u32 id);

#define GRAVITY   0.3125f       /* pixels a frame, 50 of which are a second; the original's */
#define TOP_SPEED 9.0f
#define WALL_BOUNCE 0.6f        /* what is left of the speed after one */
#define FLOOR_BOUNCE 0.45f
#define BALL_BOUNCE 0.15f
#define SOFT_LANDING 1.2f       /* no bounce from less than this */
#define GROUND_GRIP 0.6f        /* friction */
#define BALL_GRIP 0.9f
#define KNOCK 0.8f              /* wakes one that lies still */
#define ROLL 0.985f             /* what is left of the speed after a frame on the ground */
#define LEDGE_GRIP 0.7f        /* the same on a platform */
#define HARMFUL 2.5f            /* slower than this it does nothing to an enemy */
#define HARD_HIT 4.5f           /* against an enemy it bursts from here on ... */
#define HARD_WALL 8.4f          /* ... and against the level from here: a throw on the run, or from high up */
#define SOFT 2.2f               /* bits join what they touch no faster than this */
#define CRAWL 0.8f              /* how fast bits look for others */
#define RADIUS 7.5f

enum {
    /* Clay without its colour, by size; not on the disc, see looks[]. */
    PALE_BALL = 0x7F0C1A70, PALE_CRUMB, PALE_LUMP,
    WALL = 0x65,
    BITS = 4,                           /* in the game's ball */
    MOST_BALLS = 512, MOST_PLATFORMS = 64, MOST_SHOVED = 16, MOST_CLAY = 999,
    SLEEPY = 20,                        /* frames at rest */
    THROW_WAIT = 14,                    /* frames until a thrown ball can be collected */
    LOOSE = 55,                         /* frames that bits fly about before they stick again */
    CRAWL_TIME = 200, CRAWL_FAR = 60,   /* frames, and pixels */
    SHOVE_TIME = 14, SHOVE_HOP = 9,     /* frames, and pixels */
    DEF_MADE = 1, DEF_FREE = 0x80,
    IS_CLAY = 0xC1,                     /* in SpriteContext::ghost, with the ball in its pivot */
    IN_AIR = 1, IN_WALL = 2,            /* hangs */
    HAS_CLAY = 0xC000                   /* in SpawnDef::once, which clayballs do not use */
};

static s16 Round(float v) { return (s16)(v < 0 ? v - 0.5f : v + 0.5f); }
static float Abs(float v) { return v < 0 ? -v : v; }

struct Ledge;
struct ClayBall : Pickup {
    float cx, cy, vx, vy, r;                /* on a platform the speed is counted from that */
    float spin, rolled;                     /* spin: radians a frame, clockwise */
    float startX, startY, fromX, fromY;     /* where it was at the start of the frame, and of the step */
    float steep;                            /* of what it lies on: 0 = level, 1 = upright */
    float burstX, burstY;                   /* bursts in its next Tick, away from there */
    Entity *on;                             /* the platform it lies on */
    u16 rest, loose, crawl;
    u8 lying, grounded, stirred;            /* on a platform; on anything; the ones on it have to move */
    u8 bits, hangs, harmful, wait, bursts, spent;   /* spent: became part of another */
    u8 tint[3], light[3];
    ClayBall(SpawnDef *d, u32 image);
    void Tick();
    void Wake() { if (rest >= SLEEPY) stirred = 1; rest = 0; crawl = 0; if (hangs == IN_AIR) hangs = 0; }
    u8 Still() { return hangs || rest >= SLEEPY; }
    void SetBits(s32 n);
    void Tint();
    void Colour();                          /* any */
    void Paint(SpriteContext *c);
    u8 Strike(float speed, float awayX, float awayY);
    void LieOn(Ledge *l);
    void PushOut(float nx, float ny, float deep);
    void LeaveLevel();
    void Settle();
    void Show();
    void Collect();
    void Lose();
    void Burst();
    void HitEnemy();
};

/* ---- the stock ------------------------------------------------------------ */

/* The game's counter shows whether another game was started or loaded. */
static s32 count, mostSoFar;
static s32 pocket;                      /* bits that are not a ball yet */
static u8 told;

extern "C" int clay_on() { return clay_wanted() && g_pGameState && !g_pGameState->demo; }

static void Tell() { g_pPlayerState->orbs = told = count > 255 ? 255 : count; }
static void Follow() {
    static u8 begun;
    if (!begun && clay_start()) {
        begun = 1;
        count = mostSoFar = clay_start();
        Tell();
    }
    if (g_pPlayerState->orbs == told) return;
    count = mostSoFar = told = g_pPlayerState->orbs;
}

extern "C" int clay_count(int orbs) {
    if (!clay_on()) return orbs;
    Follow();
    return count;
}
/* An extra life for each hundred, but not again for balls that were thrown and collected. */
extern "C" int clay_add(int n) {
    if (!clay_on()) return 0;
    Follow();
    count += n;
    if (count > MOST_CLAY) count = MOST_CLAY;
    if (count > mostSoFar) {
        if (count / 100 > mostSoFar / 100) {
            g_pPlayerState->AddLives(1);
            PlaySoundEffect(FX_UNNAMED_EXTRA_LIFE, 0xA0, 0);
        }
        mostSoFar = count;
    }
    Tell();
    NotifyHUD(HUD_CLAY);
    return 1;
}

/* ---- the colours ---------------------------------------------------------- */

struct Sequence { u32 id; u16 number, first; u32 flags; };
struct SpriteFile { u16 count, frames; u32 pixels, palette; Sequence list; };      /* one or more of them */

/* A copy of a sprite, in shades of grey, so that a tint gives it any colour.
   gain: how bright, in percent. */
static u8 *MakePale(u8 *from, u32 wanted, u32 id, s32 gain) {
    enum { HEAD = sizeof(SpriteFile), COLOURS = 256 };
    SpriteFile *f = (SpriteFile *)from;
    if (!f || !f->palette) return 0;
    Sequence *a = 0;
    for (u32 n = 0; n < f->count; n++) if ((&f->list)[n].id == wanted) a = &f->list + n;
    if (!a) return 0;
    Frame *frames = (Frame *)(from + f->frames + a->first);
    s32 number = a->number;
    u32 end = 0;
    s32 i;
    for (i = 0; i < number; i++) {
        u16 *runs = (u16 *)(from + f->pixels + frames[i].pixels);
        u32 size = 2 + 2 * runs[0];
        for (s32 k = 1; k <= runs[0]; k++) size += runs[k] & 0xFF;
        if (frames[i].pixels + size > end) end = frames[i].pixels + size;
    }
    u32 list = number * sizeof(Frame);
    u8 *made = (u8 *)malloc(HEAD + list + COLOURS * 2 + end);
    if (!made) return 0;
    SpriteFile *to = (SpriteFile *)made;
    *to = *f;
    to->count = 1;
    to->list = *a;
    to->list.id = id;
    to->frames = HEAD;
    to->list.first = 0;
    to->list.number = number;
    to->palette = HEAD + list;
    to->pixels = HEAD + list + COLOURS * 2;
    for (i = 0; i < (s32)list; i++) made[HEAD + i] = ((u8 *)frames)[i];
    for (i = 0; i < (s32)end; i++) made[to->pixels + i] = from[f->pixels + i];
    u16 *old = (u16 *)(from + f->palette), *pale = (u16 *)(made + to->palette);
    s32 brightest = 1;
    for (s32 pass = 0; pass < 2; pass++) for (i = 0; i < COLOURS; i++) {
        s32 r = old[i] & 31, g = old[i] >> 5 & 31, b = old[i] >> 10 & 31;
        s32 light = r * 3 + g * 5 + b * 2;
        if (!pass) {
            if (old[i] != 0xFFFF && light > brightest) brightest = light;
            continue;
        }
        light = light * 31 * gain / (brightest * 100);
        if (light > 31) light = 31;
        if (!light && (old[i] & 0x7FFF)) light = 1;
        pale[i] = old[i] ? (old[i] & 0x8000) | light << 10 | light << 5 | light : 0;
    }
    return made;
}
/* Crumbs and lumps are what Klaymen bursts into. */
static struct Look { u32 id, from; s16 most, across; u8 turns, gain; } looks[] = {
    /* up to so many bits; pixels across; turns: the picture itself is turned as it rolls;
       and MakePale's gain */
    { PALE_CRUMB, 0xB868D0C6 /* KLAY_EXPLODE_PIECE_02 */, 1, 10, 1, 190 },
    { PALE_LUMP, 0xBE68D0C6 /* KLAY_EXPLODE_PIECE_01 */, 3, 17, 1, 125 },
    { PALE_BALL, SPR_OBJECT_BALL_COLLECT_ONE, BITS, 15, 0, 100 },
};
enum { LOOKS = sizeof looks / sizeof *looks, THE_BALL = 2 };

/* The sprites are in a level's file, which is gone with the level, so these are copies. */
static u8 *Pale(s32 n) {
    static u8 *pale[LOOKS];
    if (!pale[n]) pale[n] = MakePale((u8 *)LookupSpriteById(looks[n].from), looks[n].from, looks[n].id, looks[n].gain);
    return pale[n];
}
extern "C" void *clay_sprite(unsigned id, void *file) {
    if (!file) for (s32 i = 0; i < LOOKS; i++) if (looks[i].id == id) return Pale(i);
    return file;
}

/* All balls share the pictures in video memory. There is room for twenty such sprites. */
static u32 BallImage() {
    for (s32 i = 0; i < LOOKS; i++) if (Pale(i)) residentSeqs->Load(looks[i].id);
    return residentSeqs->FindSlot(PALE_BALL) ? PALE_BALL : SPR_OBJECT_BALL_COLLECT_ONE;
}

/* 128 leaves the pale ball as it is. */
static u8 tints[][3] = {
    {158, 62, 36}, {168, 136, 30}, {66, 138, 44}, {34, 124, 128}, {58, 84, 170}, {122, 60, 158},
    {168, 84, 116}, {150, 142, 126}, {166, 96, 28}
};
static u8 Limit(s32 v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

static u8 Tracing() {
    static int wanted = -1;
    if (wanted < 0) wanted = getenv("PORT_TRACE_PLAYER") != 0;
    return wanted;
}
/* All the clay there is, in bits: his, and that in the level, seen or not. */
static void CheckTotal() {
    static s32 before;
    s32 total = count * BITS + pocket;
    for (DefNode *n = g_pGameState->defs; n; n = n->next) {
        SpawnDef *d = n->item;
        if (d->type == 7 && !(d->flags & DEF_FREE)) total += (d->once & HAS_CLAY) == HAS_CLAY ? d->once >> 8 & 63 : BITS;
    }
    if (total != before) port_log("clay total %d, %d more, frame %d", total, total - before, g_pGameState->frame);
    before = total;
}
static void Trace(const char *what, ClayBall *b) {
    if (Tracing()) port_log("clay %s at %d,%d frame %d, %d left", what, (s32)b->cx, (s32)b->cy, g_pGameState->frame, count);
}

/* ---- one ball ------------------------------------------------------------- */

static float Scale() { return g_pGameState->worldScale / 65536.0f; }

ClayBall::ClayBall(SpawnDef *d, u32 image) : Pickup(d, image, 1, 1) {
    allocSize = 0x458;
    SetTick((TickFn)&ClayBall::Tick);
    ctx->SetBlend(1);
    ctx->ghost = IS_CLAY;
    ctx->pivotX = (u32)this & 0xFFFF;
    ctx->pivotY = (u32)this >> 16;
    SetAnimating(0);
    SetFrame(rand() & 7);
    /* The light of the place, which the original's balls have too. */
    ctx->GetColour(&light[0], &light[1], &light[2]);
    if ((d->once & HAS_CLAY) == HAS_CLAY) {
        SetBits(d->once >> 8 & 63);
        tint[0] = d->once;
        tint[1] = d->layer;
        tint[2] = d->channel;
    } else {
        SetBits(BITS);
        Colour();
    }
    Tint();
    cx = d->x + 6.5f * Scale();
    cy = d->y + 7.5f * Scale();
    vx = vy = spin = rolled = burstX = burstY = steep = 0;
    startX = fromX = cx;
    startY = fromY = cy;
    lying = grounded = stirred = 0;
    on = 0;
    rest = loose = crawl = 0;
    harmful = wait = bursts = spent = 0;
    /* Over a hole it stays in the air until something touches it, or it would be lost. */
    hangs = IN_AIR;
    if (g_pGameState->TileAt((s16)cx, (s16)cy) == WALL) hangs = IN_WALL;
    else for (s32 down = (s32)cy; down < g_pGameState->levelBottom; down += 16) {
        u8 tile = g_pGameState->TileAt((s16)cx, down);
        if (tile == WALL || IsSolid(tile)) {
            hangs = 0;
            break;
        }
    }
    Show();
}
void ClayBall::SetBits(s32 n) {
    bits = n < 1 ? 1 : n;
    r = RADIUS * Scale() * cbrtf(bits / (float)BITS);
    SetBaseScale((s32)(65536 * r / RADIUS));
}
void ClayBall::Colour() {
    /* The first is the game's own. */
    u8 *t = tints[clay_colours() ? rand() % (sizeof tints / sizeof *tints) : 0];
    for (s32 i = 0; i < 3; i++) tint[i] = Limit(t[i] + (clay_colours() ? rand() % 17 - 8 : 0));
}
void ClayBall::Tint() { ctx->SetColour(Limit(tint[0] * light[0] / 128), Limit(tint[1] * light[1] / 128), Limit(tint[2] * light[2] / 128)); }

/* The game has room for 100 scaled sprites in a picture. These have their own. */
static struct { PolyFT4 quads[MOST_BALLS]; s32 used; u32 frame; } shown[2];

/* mx, my: its middle on the screen. In the colour of c. */
static void Quad(ResidentSeq *s, ResidentFrame *f, SpriteContext *c, float mx, float my, float size, float turn) {
    s16 w = f->frame->box.r, h = f->frame->box.b;
    float ax = w * size / 2, ay = h * size / 2, si = sinf(turn), co = cosf(turn);
    if (!f->owned || mx < -0x200 || my < -0x200 || mx > SCREEN->w + 0x200 || my > SCREEN->h + 0x200) return;
    s32 b = SCREEN->buffer & 1;
    if (shown[b].frame != g_pGameState->frame) { shown[b].frame = g_pGameState->frame; shown[b].used = 0; }
    if (shown[b].used == MOST_BALLS) return;
    PolyFT4 *p = &shown[b].quads[shown[b].used++];
    SetPolyFT4(p);
    p->r0 = c->r; p->g0 = c->g; p->b0 = c->b;
    SetShadeTex(p, !c->shaded);
    SetSemiTrans(p, 0);
    p->x0 = Round(mx - ax * co + ay * si); p->y0 = Round(my - ax * si - ay * co);
    p->x1 = Round(mx + ax * co + ay * si); p->y1 = Round(my + ax * si - ay * co);
    p->x2 = Round(mx - ax * co - ay * si); p->y2 = Round(my - ax * si + ay * co);
    p->x3 = Round(mx + ax * co - ay * si); p->y3 = Round(my + ax * si + ay * co);
    u8 left = f->u, right = f->u + w > 255 ? 255 : f->u + w;
    p->u0 = p->u2 = left;
    p->u1 = p->u3 = right;
    p->v0 = p->v1 = f->v;
    p->v2 = p->v3 = f->v + h > 255 ? 255 : f->v + h;
    p->clut = s->clutId;
    p->tpage = f->tpage;
    ADD(p);
}

void ClayBall::Paint(SpriteContext *c) {
    s32 n = 0;
    while (n < LOOKS - 1 && bits > looks[n].most) n++;
    ResidentSeq *s = residentSeqs->FindSlot(looks[n].id);
    if (!s) s = residentSeqs->FindSlot(looks[n = THE_BALL].id);     /* not in this level */
    if (!s) s = residentSeqs->FindSlot(SPR_OBJECT_BALL_COLLECT_ONE);
    if (!s || !c->visible) return;
    /* Lumps look different from each other, balls roll through their pictures. */
    ResidentFrame *f = &s->frames[looks[n].turns ? ((u32)this >> 4) % s->count : CurrentFrame() % s->count];
    float mx = cx - ScrollX(this), my = cy - ScrollY(this);
    Quad(s, f, c, mx, my, 2 * r / looks[n].across, looks[n].turns ? rolled / r : 0);
}
extern "C" int clay_draw(void *context) {
    SpriteContext *c = (SpriteContext *)context;
    if (c->ghost != IS_CLAY) return 0;
    ((ClayBall *)((u32)(u16)c->pivotY << 16 | (u16)c->pivotX))->Paint(c);
    return 1;
}

/* Puts the picture, and the record, where the ball is. */
void ClayBall::Show() {
    float s = Scale();
    x = Unscale((s16)(cx - r * (6.5f / RADIUS)), scaleX);
    y = Unscale((s16)(cy - r), scaleY);
    boundsValid = 0;
    if (spawn) {
        spawn->x = (s16)(cx - 6.5f * s);
        spawn->y = (s16)(cy - 7.5f * s);
        s16 far = (s16)r + 9;
        spawn->area.l = (s16)cx - far;
        spawn->area.r = (s16)cx + far;
        spawn->area.t = (s16)cy - far;
        spawn->area.b = (s16)cy + far;
        spawn->once = HAS_CLAY | bits << 8 | tint[0];
        spawn->layer = tint[1];
        spawn->channel = tint[2];
    }
}
/* The player died and the level is put back. Clay stays as it lies, and what he has stays gone:
   otherwise dying would make clay out of nothing. */
extern "C" void clay_forget(void *def) {
    SpawnDef *d = (SpawnDef *)def;
    if (d->type == 7 && d->once == HAS_CLAY) d->flags = DEF_MADE | DEF_FREE;
}

/* ---- platforms ------------------------------------------------------------ */

/* They are not tiles. dx and dy: how far it moved in this step; vx and vy: its speed
   without the jitter of whole pixels. */
struct Ledge { Entity *e; Rect box; s16 at; float dx, dy, vx, vy, oldVy; };
static Ledge ledges[MOST_PLATFORMS];
static s32 ledgeCount;

static void GatherLedges() {
    static Ledge old[MOST_PLATFORMS];
    s32 oldCount = ledgeCount, i;
    for (i = 0; i < oldCount; i++) old[i] = ledges[i];
    ledgeCount = 0;
    for (SolidNode *n = g_pGameState->solids; n && ledgeCount < MOST_PLATFORMS; n = n->next) {
        Entity *e = n->item;
        if (!e || !(e->mask & 8) || !e->Send(EV_FIND_PLATFORM, 0, 0)) continue;
        Ledge *l = &ledges[ledgeCount++];
        l->e = e;
        e->GetScreenBox(&l->box);
        l->at = e->WorldX();
        l->dx = l->dy = l->vx = l->vy = l->oldVy = 0;
        for (i = 0; i < oldCount; i++) if (old[i].e == e) {
            l->dx = l->at - old[i].at;
            l->dy = l->box.t - old[i].box.t;
            if (Abs(l->dx) > 24 || Abs(l->dy) > 24) l->dx = l->dy = 0;     /* it went somewhere else */
            l->vx = old[i].vx + (l->dx - old[i].vx) / 3;
            l->vy = old[i].vy + (l->dy - old[i].vy) / 3;
            l->oldVy = old[i].vy;
            break;
        }
    }
}
static Ledge *FindLedge(Entity *e) {
    for (s32 i = 0; e && i < ledgeCount; i++) if (ledges[i].e == e) return &ledges[i];
    return 0;
}
/* One that is under the ball, or up to `far` below it. */
static Ledge *LedgeUnder(ClayBall *b, float far) {
    for (s32 i = 0; i < ledgeCount; i++) {
        Ledge *l = &ledges[i];
        if (b->cx >= l->box.l && b->cx <= l->box.r && b->cy < l->box.t + 6 && b->cy + b->r + far >= l->box.t) return l;
    }
    return 0;
}

/* ---- moving --------------------------------------------------------------- */

/* A frame is done in small steps. In each, everything moves, then what is inside something
   else is pushed out, a few times over, and the way it went is its new speed. That keeps heaps
   steady. What touched what is noted, for bounces and friction, which come last. */
enum { STEPS = 4, PASSES = 3, MOST_TOUCHES = 4096 };

struct Touch { ClayBall *a, *b; float nx, ny, into, deep; };    /* b: 0 = the level; n points to a */
static Touch touches[MOST_TOUCHES];
static s32 touchCount;

static void Note(ClayBall *a, ClayBall *b, float nx, float ny, float deep) {
    for (s32 i = touchCount - 1; i >= 0 && i > touchCount - 200; i--) {
        Touch *t = &touches[i];
        if (t->a == a && t->b == b && nx * t->nx + ny * t->ny > 0.9f) { t->deep += deep; return; }
    }
    if (touchCount == MOST_TOUCHES) return;
    Touch *t = &touches[touchCount++];
    t->a = a;
    t->b = b;
    t->nx = nx;
    t->ny = ny;
    t->deep = deep;
    t->into = (a->vx - (b ? b->vx : 0)) * nx + (a->vy - (b ? b->vy : 0)) * ny;
}

/* The height of the ground there, from `from` down; far away if there is none. */
static float Ground(float px, float from, float to) {
    for (s32 row = (s32)from & ~15; row <= to; row += 16) {
        u8 tile = g_pGameState->TileAt((s16)px, row);
        if (tile == WALL) return row;
        if (IsSolid(tile)) return row + 15 - g_pGameState->SlopeHeight(tile, (s32)px);
    }
    return 32000;
}

/* Its speed is counted from the platform it lies on, or that what it lies on lies on. */
void ClayBall::LieOn(Ledge *l) {
    Ledge *was = FindLedge(on);
    lying = 1;
    if (l == was) return;
    float x = (l ? l->vx : 0) - (was ? was->vx : 0), y = (l ? l->vy : 0) - (was ? was->vy : 0);
    vx -= x;
    vy -= y;
    fromX += x / STEPS;
    fromY += y / STEPS;
    on = l ? l->e : 0;
}

void ClayBall::PushOut(float nx, float ny, float deep) {
    cx += nx * deep;
    cy += ny * deep;
    Note(this, 0, nx, ny, deep);
    if (ny < -0.5f) grounded = 1;
}

/* Out of the level, by the deepest place first. */
void ClayBall::LeaveLevel() {
    for (s32 again = 0; again < 3; again++) {
        float deep = 0.01f, nx = 0, ny = 0;
        Ledge *ledge = 0;
        /* Walls: the nearest point of each. A ball that rolls over their joints feels only the
           one below it, as it is no longer in the next after it is out of this. */
        for (s32 ty = (s32)(cy - r) & ~15; ty < cy + r; ty += 16)
            for (s32 tx = (s32)(cx - r) & ~15; tx < cx + r; tx += 16) {
                if (g_pGameState->TileAt(tx, ty) != WALL) continue;
                float qx = cx < tx ? tx : cx > tx + 16 ? tx + 16 : cx, qy = cy < ty ? ty : cy > ty + 16 ? ty + 16 : cy;
                float dx = cx - qx, dy = cy - qy, far = dx * dx + dy * dy;
                if (far >= r * r) continue;
                if (far > 0.01f) {
                    far = sqrtf(far);
                    if (r - far > deep) { deep = r - far; nx = dx / far; ny = dy / far; }
                } else {
                    /* Its middle is in it: back to where it came from. */
                    dx = fromX - (tx + 8);
                    dy = fromY - (ty + 8);
                    u8 side = Abs(dx) > Abs(dy);
                    nx = side ? (dx < 0 ? -1 : 1) : 0;
                    ny = side ? 0 : dy < 0 ? -1 : 1;
                    deep = r + (side ? 8 - Abs(cx - (tx + 8)) : 8 - Abs(cy - (ty + 8)));
                }
            }
        /* The ground, which can be jumped through from below. */
        float under = Ground(cx, cy, cy + r + 2), slope = 0;
        u8 flat = 0;
        if (under < 30000) {
            float a = Ground(cx - 4, cy - 6, cy + r + 8), b = Ground(cx + 4, cy - 6, cy + r + 8);
            if (Abs(a - under) < 8 && Abs(b - under) < 8) {
                flat = 1;
                slope = (b - a) / 8;
                float n = 1 / sqrtf(1 + slope * slope), in = r - (under - cy) * n;
                if (in > deep && (in < 6 || vy >= 0)) { deep = in; nx = slope * n; ny = -n; }
            }
        }
        /* Its edges, and where it bends. */
        for (s32 px = (s32)(cx - r) + 1; px < cx + r; px++) {
            float h = Ground(px, cy - 4, cy + r);
            if (h > cy + r || h < cy - 4) continue;
            float dx = cx - px, dy = cy - h, far = sqrtf(dx * dx + dy * dy), in = r - far;
            if (in <= deep + (flat ? 1.2f : 0) || in > 6 || far < 0.1f) continue;
            deep = in; nx = dx / far; ny = dy / far;
        }
        for (s32 i = 0; i < ledgeCount; i++) {
            Ledge *l = &ledges[i];
            if (cy > l->box.t + 6 || cy + r < l->box.t || cx + r < l->box.l || cx - r > l->box.r) continue;
            float qx = cx < l->box.l ? l->box.l : cx > l->box.r ? l->box.r : cx, dx = cx - qx, dy = cy - l->box.t;
            float far = sqrtf(dx * dx + dy * dy), in = r - far;
            if (dx == 0) { in = cy + r - l->box.t; far = -dy; }
            if (in <= deep || (vy < -1 && in > 6)) continue;
            deep = in; ledge = l;
            nx = dx == 0 ? 0 : dx / far;
            ny = dx == 0 ? -1 : dy / far;
        }
        if (cx - r < 0 && r - cx > deep) { deep = r - cx; nx = 1; ny = 0; ledge = 0; }
        if (cx + r > g_pGameState->levelRight && cx + r - g_pGameState->levelRight > deep) {
            deep = cx + r - g_pGameState->levelRight; nx = -1; ny = 0; ledge = 0;
        }
        if (nx == 0 && ny == 0) return;
        if (ledge) LieOn(ledge);
        PushOut(nx, ny, deep);
        if (ny < -0.5f) steep = Abs(nx);
    }
}

/* ---- all of them ---------------------------------------------------------- */

static ClayBall *balls[MOST_BALLS];
static s32 ballCount;
static u32 movedAt;
static GameState *movedIn;

static void Gather() {
    ballCount = 0;
    for (TickNode *n = g_pGameState->ticking; n && ballCount < MOST_BALLS; n = n->next)
        if (n->item->tick == (TickFn)&ClayBall::Tick && !((ClayBall *)n->item)->spent) balls[ballCount++] = (ClayBall *)n->item;
}

/* Bits that touch become one lump, or a ball. */
static u8 Join(ClayBall *a, ClayBall *b, float speed) {
    if (a->bits + b->bits > BITS) return 0;
    if (a->loose || b->loose || a->harmful || b->harmful || a->hangs || b->hangs || speed > SOFT) return 0;
    if (b->bits > a->bits) { ClayBall *c = a; a = b; b = c; }
    s32 all = a->bits + b->bits;
    for (s32 i = 0; i < 3; i++) a->tint[i] = (a->tint[i] * a->bits + b->tint[i] * b->bits) / all;
    a->Tint();
    a->Wake();
    /* Where their weight is, and as fast. */
    a->cx += (b->cx - a->cx) * b->bits / all;
    a->cy += (b->cy - a->cy) * b->bits / all;
    a->vx += (b->vx - a->vx) * b->bits / all;
    a->vy += (b->vy - a->vy) * b->bits / all;
    a->fromX = a->cx - a->vx / STEPS;
    a->fromY = a->cy - a->vy / STEPS;
    a->SetBits(all);
    b->spent = 1;
    return 1;
}
/* Bits that lie about roll towards the nearest others on their level, for a while. */
static void Crawl(ClayBall *b) {
    if (b->bits >= BITS || b->loose || b->harmful || b->hangs || b->crawl >= CRAWL_TIME || Abs(b->vx) > CRAWL) return;
    ClayBall *to = 0;
    float best = CRAWL_FAR;
    for (s32 i = 0; i < ballCount; i++) {
        ClayBall *o = balls[i];
        if (o == b || o->spent || o->loose || o->hangs || o->bits + b->bits > BITS || Abs(o->cy + o->r - b->cy - b->r) > 10) continue;
        float far = Abs(o->cx - b->cx) - o->r;
        if (far < best) { best = far; to = o; }
    }
    if (!to) return;
    b->rest = 0;
    b->crawl++;
    b->vx += to->cx > b->cx ? 0.08f : -0.08f;
}

/* How much of a push each of two gets: the lighter one more, one at rest nothing. */
static float ShareOf(ClayBall *a, ClayBall *b) { return a->Still() ? 0 : b->Still() ? 1 : b->bits / (float)(a->bits + b->bits); }

/* Two balls cannot be in the same place. One at rest gives way only to a knock. */
static void Part(ClayBall *a, ClayBall *b) {
    float dx = a->cx - b->cx, dy = a->cy - b->cy, reach = a->r + b->r;
    if (dx > reach || dx < -reach || dy > reach || dy < -reach) return;
    if (a->spent || b->spent || (a->Still() && b->Still())) return;
    float far = dx * dx + dy * dy;
    if (far >= reach * reach) return;
    if (far < 0.01f) { dx = 0.1f; dy = 0.1f; far = 0.02f; }
    far = sqrtf(far);
    float nx = dx / far, ny = dy / far, deep = reach - far;
    float vx = a->vx - b->vx, vy = a->vy - b->vy;
    if (vx * nx + vy * ny < -KNOCK) { a->Wake(); b->Wake(); }
    if (Join(a, b, Abs(vx) + Abs(vy))) return;
    /* One that was put into another comes out bit by bit, not with a bang. */
    if (deep > 2) deep = 2 + (deep - 2) * 0.3f;
    float share = ShareOf(a, b);
    a->cx += nx * deep * share;
    a->cy += ny * deep * share;
    b->cx -= nx * deep * (1 - share);
    b->cy -= ny * deep * (1 - share);
    Note(a, b, nx, ny, deep);
    /* The upper one goes where the lower one is taken. */
    if (ny < -0.5f) { a->grounded = 1; if (b->on && !a->Still()) a->LieOn(FindLedge(b->on)); }
    if (ny > 0.5f) { b->grounded = 1; if (a->on && !b->Still()) b->LieOn(FindLedge(a->on)); }
}

/* A thrown ball that hits this hard bursts. */
u8 ClayBall::Strike(float speed, float awayX, float awayY) {
    if (!harmful || speed < HARD_WALL) return 0;
    bursts = 1;
    burstX = awayX * speed;
    burstY = awayY * speed;
    return 1;
}

/* Bounce, friction, and spin. */
static void Answer(Touch *t) {
    ClayBall *a = t->a, *b = t->b;
    if (a->spent || (b && b->spent)) return;
    float shareA = b ? ShareOf(a, b) : 1, shareB = 1 - shareA;
    if (b ? a->Still() && b->Still() : a->Still()) return;
    float vx = a->vx - (b ? b->vx : 0), vy = a->vy - (b ? b->vy : 0), now = vx * t->nx + vy * t->ny;
    /* Being pushed out must not make it faster than it was; only a bounce sends it back. */
    float want = t->into >= 0 ? t->into : t->into < -SOFT_LANDING ? -t->into * (b ? BALL_BOUNCE : t->ny < -0.5f ? FLOOR_BOUNCE : WALL_BOUNCE) : 0;
    float push = want - now;
    a->vx += push * t->nx * shareA;
    a->vy += push * t->ny * shareA;
    if (b) {
        b->vx -= push * t->nx * shareB;
        b->vy -= push * t->ny * shareB;
    } else if (a->harmful && t->into < -HARMFUL) {
        if (!a->bursts) a->Strike(-t->into, t->nx, t->ny);
        a->Play(FX_KLAY_BOINK);
    }
    /* Along the surface: what rolls does not slip, but the grip is only as good as the push. */
    float tx = -t->ny, ty = t->nx;
    float slip = vx * tx + vy * ty - a->spin * a->r - (b ? b->spin * b->r : 0);
    float grip = (t->into < 0 ? -t->into : 0) + t->deep * STEPS;
    grip *= b ? BALL_GRIP : GROUND_GRIP;
    float hold = slip * 2 / 7;
    if (hold > grip) hold = grip;
    if (hold < -grip) hold = -grip;
    a->vx -= hold * tx * shareA;
    a->vy -= hold * ty * shareA;
    a->spin += 2.5f * hold * shareA / a->r;
    if (b) {
        b->vx += hold * tx * shareB;
        b->vy += hold * ty * shareB;
        b->spin += 2.5f * hold * shareB / b->r;
    }
}

static void MoveAll() {
    if (movedAt == g_pGameState->frame && movedIn == g_pGameState) return;
    movedAt = g_pGameState->frame;
    movedIn = g_pGameState;
    Gather();
    GatherLedges();
    s32 i, k, step, pass;
    for (i = 0; i < ballCount; i++) {
        ClayBall *b = balls[i];
        if (b->hangs == IN_AIR && LedgeUnder(b, 200)) b->hangs = 0;      /* it can be caught */
        b->lying = b->grounded = 0;
        b->steep = 0;
        if (b->loose) b->loose--;
        /* What lies on one that moves away falls after it. */
        if (b->stirred) {
            b->stirred = 0;
            for (k = 0; k < ballCount; k++) {
                ClayBall *o = balls[k];
                if (o != b && !o->hangs && o->rest >= SLEEPY && o->cy < b->cy + 2 && Abs(o->cx - b->cx) < o->r + b->r + 2 && b->cy - o->cy < o->r + b->r + 2) o->Wake();
            }
        }
        b->startX = b->cx;
        b->startY = b->cy;
        Ledge *l = b->Still() ? 0 : FindLedge(b->on);
        if (!l) continue;
        /* What it lies on takes it along; stopping short throws it up. */
        b->cx += l->dx;
        b->cy += l->dy;
        if (l->oldVy - l->vy < -1) b->vy += 3 * (l->oldVy - l->vy);
    }
    for (i = 0; i < ballCount; i++) Crawl(balls[i]);
    for (step = 0; step < STEPS; step++) {
        touchCount = 0;
        for (i = 0; i < ballCount; i++) {
            ClayBall *b = balls[i];
            b->fromX = b->cx;
            b->fromY = b->cy;
            if (b->Still() || b->spent) continue;
            b->vy += GRAVITY / STEPS;
            float fast = sqrtf(b->vx * b->vx + b->vy * b->vy);
            if (fast > TOP_SPEED) { b->vx *= TOP_SPEED / fast; b->vy *= TOP_SPEED / fast; }
            b->cx += b->vx / STEPS;
            b->cy += b->vy / STEPS;
        }
        for (pass = 0; pass < PASSES; pass++) {
            for (i = 0; i < ballCount; i++)
                for (k = i + 1; k < ballCount; k++) Part(balls[i], balls[k]);
            for (i = 0; i < ballCount; i++) if (!balls[i]->Still() && !balls[i]->spent) balls[i]->LeaveLevel();
        }
        for (i = 0; i < ballCount; i++) {
            ClayBall *b = balls[i];
            if (b->Still() || b->spent) continue;
            b->vx = (b->cx - b->fromX) * STEPS;
            b->vy = (b->cy - b->fromY) * STEPS;
        }
        for (i = 0; i < touchCount; i++) Answer(&touches[i]);
    }
    for (i = 0; i < ballCount; i++) balls[i]->Settle();
}
void ClayBall::Settle() {
    if (Still() || spent) return;
    if (!lying && on) LieOn(0);
    if (grounded) {
        /* Clay does not roll for ever. */
        vx *= on ? LEDGE_GRIP : ROLL;
        spin *= on ? LEDGE_GRIP : ROLL;
        if (steep < 0.2f && Abs(vx) < 0.15f && Abs(vy) < 0.4f) { vx = 0; spin = 0; }
    }
    if (Abs(vx) + Abs(vy) < HARMFUL) harmful = 0;
    rolled += spin * r;
    if (Abs(cx - startX) + Abs(cy - startY) < 0.35f && !on && !loose) rest++;
    else rest = 0;
    if (rest >= SLEEPY) vx = vy = spin = 0;
}
/* What lay on a ball that is taken away has to fall. */
static void WakeAround(ClayBall *from) {
    Gather();
    for (s32 i = 0; i < ballCount; i++) {
        ClayBall *b = balls[i];
        float near = (from->r + b->r) * 1.5f;
        if (!b->hangs && Abs(b->cx - from->cx) < near && Abs(b->cy - from->cy) < near) b->rest = 0;
    }
}

/* It is gone from the level: the record can be used for the next ball that is thrown. */
static void GiveBack(ClayBall *b) {
    if (b->spawn) {
        b->spawn->flags |= DEF_FREE;
        b->spawn->once = HAS_CLAY;      /* and no bits */
    }
    b->spawn = 0;
}
static SpawnDef *TakeDef() {
    for (DefNode *n = g_pGameState->defs; n; n = n->next)
        if (n->item->flags & DEF_FREE) {
            n->item->flags &= ~DEF_FREE;
            return n->item;
        }
    SpawnDef *d = new SpawnDef;
    d->group = 0;
    d->once = 0;
    d->type = 7;                        /* a clayball */
    d->layer = d->channel = 0;
    d->flags = DEF_MADE;                /* not DEF_ADDED: those are forgotten when he dies */
    g_pGameState->AddDef(d);
    return d;
}

/* Four bits make a ball for the counter; what is left over is kept for the next. */
void ClayBall::Collect() {
    WakeAround(this);
    pocket += bits;
    if (pocket >= BITS) {
        g_pPlayerState->AddOrbs(pocket / BITS);
        pocket %= BITS;
        Play(FX_PICKUP_OBJECT);
    }
    GiveBack(this);
    FlyTo(0x18, 0x16, 1);
}
void ClayBall::Lose() {
    if (!spent) Trace("lost", this);
    GiveBack(this);
    g_pGameState->Send(EV_REMOVE, 0, this);
}

static ClayBall *NewBall(SpawnDef *d) { return new ClayBall(d, BallImage()); }
static void AddBall(ClayBall *b) {
    b->hangs = 0;
    g_pGameState->Add(b);
    g_pGameState->AddSolid(b);
}

/* Clay near it is thrown about: the nearer and lighter, the faster. */
static void Blast(float x, float y, float reach, float speed, ClayBall *but) {
    Gather();
    for (s32 i = 0; i < ballCount; i++) {
        ClayBall *b = balls[i];
        float dx = b->cx - x, dy = b->cy - y, far = 1 + sqrtf(dx * dx + dy * dy);
        if (b == but || b->hangs || far >= reach) continue;
        float push = (1 - far / reach) * speed * 2 * BITS / (BITS + b->bits);
        b->Wake();
        b->vx += dx / far * push;
        b->vy += dy / far * push - push * 0.3f;
    }
}

/* Into its bits, and what lies around is thrown about. */
void ClayBall::Burst() {
    bursts = harmful = 0;
    if (bits < 2) return;
    Gather();
    s32 lumps = bits, left = bits, i;
    if (ballCount + lumps > MOST_BALLS) return;
    Blast(cx, cy, 60, 4.3f, this);
    float fromX = cx, fromY = cy, scale = Scale();
    for (i = lumps; i > 0; i--) {
        s32 n = left / i;
        left -= n;
        ClayBall *b = this;
        if (i > 1) {
            SpawnDef *d = TakeDef();
            d->x = (s16)(fromX - 6.5f * scale);
            d->y = (s16)(fromY - 7.5f * scale);
            d->once = HAS_CLAY | n << 8 | tint[0];
            d->layer = tint[1];
            d->channel = tint[2];
            b = NewBall(d);
            AddBall(b);
        } else SetBits(n);
        b->cx = fromX + (rand() % 5 - 2);
        b->cy = fromY + (rand() % 5 - 2);
        b->vx = burstX * 0.35f + (rand() % 100 - 50) / 13.0f * scale;
        b->vy = burstY * 0.35f - (rand() % 100) / 25.0f * scale;
        b->on = 0;
        b->rest = b->crawl = 0;
        b->loose = LOOSE + rand() % 20;
        b->wait = THROW_WAIT;
    }
    Trace("burst", this);
}

/* ---- pushing enemies ------------------------------------------------------ */

/* One that is hit hard flies back first; the hit counts at the end of that. */
static struct Shoved { Entity *who; float speed, part; s16 left; u8 hard; } shoved[MOST_SHOVED];

static void Shove(Entity *who, float speed, u8 hard) {
    s32 i, at = -1;
    for (i = 0; i < MOST_SHOVED; i++) {
        if (shoved[i].who == who) { at = i; break; }
        if (!shoved[i].who && at < 0) at = i;
    }
    if (at < 0) {
        if (hard) who->Send(EV_SHOT, 0, g_pGameState->subject);
        return;
    }
    Shoved *s = &shoved[at];
    if (s->who != who) { s->who = who; s->part = 0; s->left = SHOVE_TIME; s->hard = 0; }
    s->speed = speed;
    s->hard |= hard;
}
static u8 Stands(s16 px, s16 py) {
    for (s16 down = -8; down <= 16; down += 8) {
        u8 tile = g_pGameState->TileAt(px, py + down);
        if (tile == WALL || IsSolid(tile)) return 1;
    }
    return 0;
}
static void MoveShoved() {
    for (s32 i = 0; i < MOST_SHOVED; i++) {
        Shoved *s = &shoved[i];
        if (!s->who) continue;
        SolidNode *n = g_pGameState->solids;
        while (n && n->item != s->who) n = n->next;
        Entity *e = s->who;
        if (!n || !(e->mask & 4)) { s->who = 0; continue; }
        s->left--;
        s->part += s->speed;
        s->speed *= 0.93f;
        s16 by = (s16)s->part, side = by < 0 ? -1 : 1;
        s->part -= by;
        s16 px = e->WorldX(), py = e->WorldY();
        /* Not into a wall, and not off an edge. */
        u8 stopped = g_pGameState->TileAt(px + by + side * 14, py - 12) == WALL || (Stands(px, py) && !Stands(px + by, py));
        if (!stopped) e->x += Unscale(by, e->scaleX);
        /* Up and down again, by a parabola that ends where it began. */
        s32 t = SHOVE_TIME - s->left, all = SHOVE_TIME;
        if (s->hard) e->y -= 4 * SHOVE_HOP * t * (all - t) / (all * all) - 4 * SHOVE_HOP * (t - 1) * (all - t + 1) / (all * all);
        if (s->left > 0) continue;
        u8 hard = s->hard;
        s->who = 0;
        if (!hard) continue;
        e->Send(EV_SHOT, 0, g_pGameState->subject);
        Blast(e->WorldX(), e->WorldY() - 12, 90, 8, 0);     /* it blows up */
    }
}

void ClayBall::HitEnemy() {
    Point lo, hi;
    lo.x = (s16)(cx - r); lo.y = (s16)(cy - r);
    hi.x = (s16)(cx + r); hi.y = (s16)(cy + r);
    for (SolidNode *n = g_pGameState->solids; n; n = n->next) {
        Entity *e = n->item;
        if (!e || !(e->mask & 4) || !e->Overlaps(lo, hi)) continue;
        float speed = sqrtf(vx * vx + vy * vy), way = vx < 0 ? -1 : 1;
        u8 hard = speed > HARD_HIT;
        /* A boss keeps its place. */
        if (g_pPlayerState->bossHP) { if (!e->Send(EV_SHOT, 0, this)) continue; }
        else Shove(e, way * (hard ? 5.5f : 2.0f) * Scale(), hard);
        Trace(hard ? "hit" : "nudged", this);
        Play(FX_KLAY_BOINK);
        harmful = 0;
        if (hard) {
            bursts = 1;
            burstX = -vx;
            burstY = -2;
        } else {
            vx = -vx * 0.4f;
            vy = -2;
        }
        return;
    }
}

void ClayBall::Tick() {
    MoveAll();
    if (spent) {
        Lose();
        return;
    }
    if (harmful) HitEnemy();
    if (bursts) Burst();
    Show();
    s16 turned = (s32)(rolled / (r * 0.785f)) & 7;
    if (rolled != 0 && turned != CurrentFrame()) SetFrame(turned);
    Entity::Update();
    if (wait) wait--;
    if (cy > g_pGameState->levelBottom + 64) {
        Lose();
        return;
    }
    if ((g_pGameState->frame & 3) == phase && IsOffScreen() && (!spawn || g_pGameState->IsOffScreen(spawn))) {
        FreeSpawn();
        g_pGameState->Send(EV_REMOVE, 0, this);
        return;
    }
    Point lo, hi;
    lo.x = (s16)(cx - r); lo.y = (s16)(cy - r);
    hi.x = (s16)(cx + r); hi.y = (s16)(cy + r);
    if (taken || (!wait && g_pGameState->AnyInBox(lo, hi, 2))) Collect();
}

extern "C" void *clay_make(void *spawn, int burst) {
    if (!clay_on() || !g_pGameState->IsPlatformLevel()) return 0;
    ClayBall *b = NewBall((SpawnDef *)spawn);
    if (burst) {
        Trace("given", b);
        b->hangs = 0;
        b->vx = (rand() % 200 - 100) / 40.0f;
        b->vy = -2 - rand() % 100 / 40.0f;
        b->wait = THROW_WAIT;
    }
    return b;
}

/* ---- for tests ------------------------------------------------------------ */

/* PORT_CLAY_RAIN=n: so many balls fall next to him. */
static void Rain() {
    static s32 left = -1;
    if (left < 0) left = getenv("PORT_CLAY_RAIN") ? atoi(getenv("PORT_CLAY_RAIN")) : 0;
    Player *p = (Player *)g_pGameState->subject;
    if (!left || !p || p != g_pGameState->player || g_pGameState->frame < 120 || (g_pGameState->frame & 3)) return;
    left--;
    SpawnDef *d = TakeDef();
    d->once = 0;
    d->x = p->WorldX() + 100 + rand() % 9;
    d->y = p->WorldY() - 150;
    ClayBall *b = NewBall(d);
    b->vy = 5;
    AddBall(b);
}
/* How well a pile lies. */
static void Report() {
    if (g_pGameState->frame % 50) return;
    float deep = 0, fast = 0, l = 1e9f, r = -1e9f, high = 1e9f, low = -1e9f;
    s32 awake = 0, i, k;
    Gather();
    for (i = 0; i < ballCount; i++) {
        ClayBall *a = balls[i];
        if (a->hangs) continue;
        if (!a->Still()) awake++;
        if (Abs(a->vx) + Abs(a->vy) > fast) fast = Abs(a->vx) + Abs(a->vy);
        if (a->cx < l) l = a->cx;
        if (a->cx > r) r = a->cx;
        if (a->cy < high) high = a->cy;
        if (a->cy > low) low = a->cy;
        for (k = i + 1; k < ballCount; k++) {
            ClayBall *b = balls[k];
            float dx = a->cx - b->cx, dy = a->cy - b->cy, in = a->r + b->r - sqrtf(dx * dx + dy * dy);
            if (!b->hangs && in > deep) deep = in;
        }
    }
    port_log("clay pile frame %d: %d balls, %d awake, overlap %d%%, fastest %d/100, %d wide, %d high",
             g_pGameState->frame, ballCount, awake, (s32)(deep * 100 / (2 * RADIUS)), (s32)(fast * 100), (s32)(r - l), (s32)(low - high));
}

/* ---- throwing ------------------------------------------------------------- */

extern "C" int clay_ready() {
    if (!clay_on() || g_pPlayerState->bullets || !g_pGameState->IsPlatformLevel()) return 0;
    Follow();
    return count > 0;
}
extern "C" int clay_again(void *player) { return clay_ready() && (((Player *)player)->pInput->held & shootButton); }

/* He throws clay twice as fast as he shoots. */
extern "C" void clay_frame() {
    static GameState *in;
    static u32 last;
    if (!g_pGameState || g_pGameState->paused || g_pGameState->worldFrozen) return;
    if (in != g_pGameState || g_pGameState->frame < last) for (s32 i = 0; i < MOST_SHOVED; i++) shoved[i].who = 0;
    in = g_pGameState;
    last = g_pGameState->frame;
    MoveShoved();
    Rain();
    if (Tracing()) { CheckTotal(); Report(); }
    if (!clay_ready()) return;
    Player *p = (Player *)g_pGameState->subject;
    if (p && p == g_pGameState->player && p->isShooting && p->holdCount > 1) p->holdCount--;
}

/* Up throws it high, ducking rolls it. */
extern "C" int clay_throw(void *player) {
    Player *p = (Player *)player;
    if (!clay_on() || g_pPlayerState->bullets || !g_pGameState->IsPlatformLevel()) return 0;
    if (!clay_ready()) return 1;
    float s = Scale(), way = p->flipX ? -1 : 1;
    SpawnDef *d = TakeDef();
    d->once = 0;
    d->x = p->TransformX(p->x + (p->flipX ? -0x14 : 0x14)) - (s16)(6.5f * s);
    d->y = p->TransformY(p->y + p->shotY) - (s16)(7.5f * s);
    /* Not into a wall that he stands against. */
    if (g_pGameState->TileAt(d->x + (s16)((6.5f + way * RADIUS) * s), d->y + (s16)(7.5f * s)) == WALL)
        d->x = p->WorldX() - (s16)(6.5f * s);
    ClayBall *b = NewBall(d);
    b->harmful = 1;
    b->wait = THROW_WAIT;
    if (p->pInput->held & PADLup) { b->vx = way * 2.6f * s; b->vy = -8.2f * s; }
    else if (p->pInput->held & PADLdown) { b->vx = way * 6 * s; b->vy = 0.5f; }
    else { b->vx = way * 7.5f * s; b->vy = -3 * s; }
    AddBall(b);
    count--;
    Tell();
    NotifyHUD(HUD_CLAY);
    Trace("thrown", b);
    return 1;
}

/* ---- the third digit ------------------------------------------------------ */

static HudDigit *hundreds;

extern "C" void clay_hud(int what) {
    if (what == CLAY_HUD_NEW) hundreds = clay_on() ? new HudDigit(37, 32, -32, clay_count(0), 100, 0) : 0;
    HudDigit *h = hundreds;
    if (!h) return;
    s32 now = clay_count(g_pPlayerState->orbs);
    switch (what) {
    case CLAY_HUD_ADD: g_pGameState->Add(h); break;
    case CLAY_HUD_TICK: g_pGameState->AddTicking(h); break;
    case CLAY_HUD_WAKE: h->Wake(); break;
    case CLAY_HUD_SET: h->SetNow(now); break;
    case CLAY_HUD_COUNT: h->CountTo(now); break;
    case CLAY_HUD_HOLD: h->Hold(); break;
    case CLAY_HUD_RELEASE: h->Release(); break;
    case CLAY_HUD_HIDE:
        g_pGameState->RemoveDrawing(h->ctx);
        g_pGameState->RemoveTicking(h);
        break;
    case CLAY_HUD_DELETE:
        delete h;
        hundreds = 0;
        break;
    }
}

/* From a hundred on the other two move aside, and it counts faster than the original. */
extern "C" void clay_digit(void *digit) {
    HudDigit *d = (HudDigit *)digit;
    Hud *hud = g_pGameState->hud;
    if (!hundreds || !hud || (d != hundreds && d != hud->clayTens && d != hud->clayOnes)) return;
    if (d->countdown > 2) d->countdown = 2;
    if (d->value >= 100 && d != hundreds) d->x = d->baseX + 12;
    else if (d == hud->clayTens) d->x = d->baseX;
}
