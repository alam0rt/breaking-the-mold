/*
 * Clay in the level, and Klaymen throwing it. See include/clay.h.
 *
 * The balls that belong to the level stay where they are until clay or a blast
 * knocks them loose. What is loose, and what he throws, is a material: see
 * include/clay_sim.h. Here is what connects that to the game: tiles, platforms,
 * enemies, the player, the counter and the drawing list. No clay is made or
 * lost, see CheckTotal.
 *
 * ClayBall has no virtual methods of its own, so it uses the table of the ClayPickup:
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
#include "clay_sim.h"
#include "picture.h"

extern "C" void *malloc(u32 size);
extern "C" float sinf(float v);
extern "C" float cosf(float v);
extern "C" char *getenv(const char *name);
extern "C" int atoi(const char *text);
extern "C" void port_log(const char *format, ...);
extern "C" void *LookupSpriteById(u32 id);

#define RADIUS 7.5f
#define HARD_HIT 0.12f          /* an enemy goes down when this much of a ball hits it fast */
#define LOOSENS 1.5f            /* clay this fast takes a ball of the level along */

enum {
    PALE_BALL = 0x7F0C1A70,             /* the clayball without its colour; not on the disc */
    WALL = 0x65,
    MOST_BALLS = 512, MOST_SOLIDS = 64, MOST_SHOVED = 16, MOST_CLAY = 999, MOST_PICTURES = 1024,
    THROW_WAIT = 25,                    /* frames until thrown clay can be collected */
    SHOVE_TIME = 14, SHOVE_HOP = 9,     /* frames, and pixels */
    BOSS_WAIT = 12,                     /* frames between two hits of a boss */
    DEF_MADE = 1, DEF_FREE = 0x80,      /* SpawnDef::flags; the second is ours: nothing is there any more */
    IS_BALL = 0xC1, IS_LAYER = 0xC2,    /* in SpriteContext::ghost: a ball, which is in its pivot, and all that is loose */
    HAS_COLOUR = 0xC000                 /* in SpawnDef::once, which clayballs do not use */
};

static s16 Round(float v) { return (s16)(v < 0 ? v - 0.5f : v + 0.5f); }
static float Abs(float v) { return v < 0 ? -v : v; }

/* One that belongs to the level. */
struct ClayBall : Pickup {
    float cx, cy, r;
    float vx, vy; u8 loose;                 /* becomes material in its next Tick, this fast */
    u8 tint[3], light[3], flies;            /* to the counter */
    ClayBall(SpawnDef *d, u32 image);
    void Tick();
    void Paint(SpriteContext *c);
    void Collect();
    void Loosen();
    void Knock(float x, float y) { loose = 1; vx = x; vy = y; }
};

/* ---- the stock ------------------------------------------------------------ */

/* The game's counter shows whether another game was started or loaded. */
static s32 count, mostSoFar;
static s32 pocket;                      /* particles that are not a ball yet */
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
/* The sprite is in a level's file, which is gone with the level, so this is a copy. */
static u8 *Pale() {
    static u8 *pale;
    if (!pale) pale = MakePale((u8 *)LookupSpriteById(SPR_OBJECT_BALL_COLLECT_ONE), SPR_OBJECT_BALL_COLLECT_ONE, PALE_BALL, 100);
    return pale;
}
extern "C" void *clay_sprite(unsigned id, void *file) { return !file && id == PALE_BALL ? Pale() : file; }

/* All balls share the pictures in video memory. There is room for twenty such sprites. */
static u32 BallImage() {
    if (Pale()) residentSeqs->Load(PALE_BALL);
    return residentSeqs->FindSlot(PALE_BALL) ? PALE_BALL : SPR_OBJECT_BALL_COLLECT_ONE;
}

/* 128 leaves the pale ball as it is. */
static u8 tints[][3] = {
    {158, 62, 36}, {168, 136, 30}, {66, 138, 44}, {34, 124, 128}, {58, 84, 170}, {122, 60, 158},
    {168, 84, 116}, {150, 142, 126}, {166, 96, 28}
};
static u8 Limit(s32 v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

static void AnyColour(u8 *tint) {
    /* The first is the game's own. */
    u8 *t = tints[clay_colours() ? rand() % (sizeof tints / sizeof *tints) : 0];
    for (s32 i = 0; i < 3; i++) tint[i] = Limit(t[i] + (clay_colours() ? rand() % 17 - 8 : 0));
}
static u8 place[3] = { 128, 128, 128 };     /* the light there */

/* ---- the balls of the level ----------------------------------------------- */

static float Scale() { return g_pGameState->worldScale / 65536.0f; }
static s32 Unit() { return clay_sim_unit(RADIUS * Scale()); }

static u8 Tracing() {
    static int wanted = -1;
    if (wanted < 0) wanted = getenv("PORT_TRACE_PLAYER") != 0;
    return wanted;
}
static void Trace(const char *what, float x, float y) {
    if (Tracing()) port_log("clay %s at %d,%d frame %d, %d left", what, (s32)x, (s32)y, g_pGameState->frame, count);
}

ClayBall::ClayBall(SpawnDef *d, u32 image) : Pickup(d, image, 1, 1) {
    allocSize = 0x458;
    SetTick((TickFn)&ClayBall::Tick);
    ctx->SetBlend(1);
    ctx->ghost = IS_BALL;
    ctx->pivotX = (u32)this & 0xFFFF;
    ctx->pivotY = (u32)this >> 16;
    SetFrame(rand() & 7);
    /* The light of the place, which the original's balls have too. */
    ctx->GetColour(&light[0], &light[1], &light[2]);
    for (s32 i = 0; i < 3; i++) place[i] = light[i];
    if ((d->once & HAS_COLOUR) == HAS_COLOUR) {
        tint[0] = d->once;
        tint[1] = d->layer;
        tint[2] = d->channel;
    } else {
        AnyColour(tint);
        d->once = HAS_COLOUR | tint[0];
        d->layer = tint[1];
        d->channel = tint[2];
    }
    ctx->SetColour(Limit(tint[0] * light[0] / 128), Limit(tint[1] * light[1] / 128), Limit(tint[2] * light[2] / 128));
    r = RADIUS * Scale();
    cx = d->x + 6.5f * Scale();
    cy = d->y + r;
    vx = vy = 0;
    loose = flies = 0;
}
/* The player died and the level is put back. Loose clay stays as it lies, and what he has stays
   gone: otherwise dying would make clay out of nothing. */
static u8 died;
extern "C" void clay_forget(void *def) {
    SpawnDef *d = (SpawnDef *)def;
    died = 1;
    if (d->type == 7 && d->once == HAS_COLOUR && !d->layer && !d->channel) d->flags = DEF_MADE | DEF_FREE;
}
static void Gone(ClayBall *b) {
    if (b->spawn) {
        b->spawn->flags |= DEF_MADE | DEF_FREE;
        b->spawn->once = HAS_COLOUR;
        b->spawn->layer = b->spawn->channel = 0;
    }
    b->spawn = 0;
}

static void Count(s32 particles) {
    s32 unit = Unit();
    pocket += particles;
    if (pocket < unit) return;
    g_pPlayerState->AddOrbs(pocket / unit);
    pocket %= unit;
    g_pGameState->subject->Play(FX_PICKUP_OBJECT);
}
void ClayBall::Collect() {
    Gone(this);
    Count(Unit());
    /* From here on it is where the flight puts it, and no longer in the level. */
    cx -= WorldX();
    cy -= WorldY();
    flies = 1;
    FlyTo(0x18, 0x16, 1);
}
static void Emit(float x, float y, float vx, float vy, u8 *tint, s32 wait) {
    u8 c[3];
    for (s32 i = 0; i < 3; i++) c[i] = Limit(tint[i] * 13 / 10);
    clay_sim_ball(x, y, RADIUS * Scale(), vx, vy, c, wait);
}
void ClayBall::Loosen() {
    Trace("loosened", cx, cy);
    Emit(cx, cy, vx, vy, tint, 10);
    Gone(this);
    g_pGameState->Send(EV_REMOVE, 0, this);
}
void ClayBall::Tick() {
    if (!loose) {
        float x, y;
        if (clay_sim_speed(cx - r - 3, cy - r - 3, cx + r + 3, cy + r + 3, &x, &y) > LOOSENS) Knock(x * 0.5f, y * 0.5f);
    }
    if (loose) {
        Loosen();
        return;
    }
    Entity::Update();
    if ((g_pGameState->frame & 3) == phase && IsOffScreen() && (!spawn || g_pGameState->IsOffScreen(spawn))) {
        FreeSpawn();
        g_pGameState->Send(EV_REMOVE, 0, this);
        return;
    }
    Point lo, hi;
    lo.x = (s16)(cx - r); lo.y = (s16)(cy - r);
    hi.x = (s16)(cx + r); hi.y = (s16)(cy + r);
    if (taken || g_pGameState->AnyInBox(lo, hi, 2)) Collect();
}

/* burst: something of the game gives it to him. */
extern "C" void *clay_make(void *spawn, int burst) {
    if (!clay_on() || !g_pGameState->IsPlatformLevel()) return 0;
    ClayBall *b = new ClayBall((SpawnDef *)spawn, BallImage());
    if (burst) b->Knock((rand() % 200 - 100) / 40.0f, -2 - rand() % 100 / 40.0f);
    return b;
}

/* ---- drawing -------------------------------------------------------------- */

/* The game has room for 100 scaled sprites in a picture. These have their own. */
static struct { PolyFT4 quads[MOST_BALLS]; PicturePacket pictures[MOST_PICTURES]; s32 used, usedPictures; u32 frame; } shown[2];

static s32 Buffer() {
    s32 b = SCREEN->buffer & 1;
    if (shown[b].frame != g_pGameState->frame) {
        shown[b].frame = g_pGameState->frame;
        shown[b].used = shown[b].usedPictures = 0;
    }
    return b;
}
/* mx, my: its middle on the screen. In the colour of c. */
static void Quad(ResidentSeq *s, ResidentFrame *f, SpriteContext *c, float mx, float my, float size, float turn) {
    s16 w = f->frame->box.r, h = f->frame->box.b;
    float ax = w * size / 2, ay = h * size / 2, si = sinf(turn), co = cosf(turn);
    if (!f->owned || mx < -0x200 || my < -0x200 || mx > SCREEN->w + 0x200 || my > SCREEN->h + 0x200) return;
    s32 b = Buffer();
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
    ResidentSeq *s = residentSeqs->FindSlot(PALE_BALL);
    if (!s) s = residentSeqs->FindSlot(SPR_OBJECT_BALL_COLLECT_ONE);
    float mx = cx, my = cy;
    if (flies) { mx += WorldX(); my += WorldY(); }
    if (s && c->visible) Quad(s, &s->frames[CurrentFrame() % s->count], c, mx - ScrollX(this), my - ScrollY(this), Scale(), 0);
}

static SpriteContext *layer;                /* its place in the drawing list is that of all loose clay */

/* It is gone from the list when the level is built again. */
static void KeepLayer() {
    if (layer) for (DrawNode *n = g_pGameState->drawing; n; n = n->next) if (n->item == layer && layer->ghost == IS_LAYER) return;
    layer = new SpriteContext(g_pGameState->subject->ctx->z);
    layer->ghost = IS_LAYER;
    g_pGameState->AddDrawing(layer);
}
extern "C" void clay_show(PortPicture *picture, int x, int y) {
    s32 b = Buffer(), i, light = 0;
    if (shown[b].usedPictures == MOST_PICTURES) return;
    /* The colour of the light there; its strength is in the shading. */
    for (i = 0; i < 3; i++) if (place[i] > light) light = place[i];
    if (light < 128) light = 128;
    PicturePacket *p = &shown[b].pictures[shown[b].usedPictures++];
    SetPicture(p, picture, x - g_pGameState->camX, y - g_pGameState->camY, place[0] * 128 / light, place[1] * 128 / light, place[2] * 128 / light);
    ADD(p);
}
/* The layer goes with the camera; the smooth-motion mod looks at where a thing is. */
extern "C" void clay_place() {
    if (!layer || !clay_on() || !clay_sim_count()) return;
    layer->drawX = -g_pGameState->camX;
    layer->drawY = -g_pGameState->camY;
}
extern "C" int clay_draw(void *context) {
    SpriteContext *c = (SpriteContext *)context;
    if (c->ghost == IS_BALL) {
        ((ClayBall *)((u32)(u16)c->pivotY << 16 | (u16)c->pivotX))->Paint(c);
        return 1;
    }
    if (c->ghost != IS_LAYER) return 0;
    /* More than there is to see: the picture can be wider than the game's. */
    s16 x = g_pGameState->camX, y = g_pGameState->camY;
    if (c == layer) clay_sim_draw(x - clay_margin_x(), y - clay_margin_y(), x + SCREEN->w + clay_margin_x(), y + SCREEN->h + clay_margin_y());
    return 1;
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
/* Clay near it is thrown about. */
static void Blast(float x, float y, float reach, float speed) {
    clay_sim_blast(x, y, reach, speed);
    for (TickNode *n = g_pGameState->ticking; n; n = n->next) {
        ClayBall *b = (ClayBall *)n->item;
        if (b->tick != (TickFn)&ClayBall::Tick) continue;
        float dx = b->cx - x, dy = b->cy - y;
        if (dx * dx + dy * dy < reach * reach) b->Knock(dx / reach * speed, dy / reach * speed - 2);
    }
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
        Blast(e->WorldX(), e->WorldY() - 12, 90, 11);       /* it blows up */
    }
}

/* ---- what clay cannot go through ------------------------------------------ */

extern "C" int clay_top(int x, int y) {
    u8 tile = g_pGameState->TileAt(x, y);
    if (tile == WALL) return y & ~15;
    if (IsSolid(tile)) return (y & ~15) + 15 - g_pGameState->SlopeHeight(tile, x);
    return -1;
}

static struct Known { Entity *e; s16 x, y; s32 wait; float hit, way; } known[MOST_SOLIDS];
static ClaySolid solids[MOST_SOLIDS];
static s32 solidCount;

/* Platforms and enemies, and how they move. */
static void GatherSolids() {
    static Known old[MOST_SOLIDS];
    s32 oldCount = solidCount, i;
    for (i = 0; i < oldCount; i++) old[i] = known[i];
    solidCount = 0;
    for (SolidNode *n = g_pGameState->solids; n && solidCount < MOST_SOLIDS; n = n->next) {
        Entity *e = n->item;
        if (!e || !(e->mask & 12)) continue;
        u8 platform = (e->mask & 8) && e->Send(EV_FIND_PLATFORM, 0, 0);
        if (!platform && !(e->mask & 4)) continue;
        Rect box;
        e->GetScreenBox(&box);
        ClaySolid *s = &solids[solidCount];
        Known *k = &known[solidCount++];
        s->l = box.l; s->t = box.t; s->r = box.r; s->b = box.b;
        s->platform = platform;
        s->vx = s->vy = s->hit = s->hitX = 0;
        k->e = e;
        k->x = e->WorldX();
        k->y = platform ? box.t : e->WorldY();
        k->wait = 0;
        k->hit = k->way = 0;
        for (i = 0; i < oldCount; i++) if (old[i].e == e) {
            s->vx = k->x - old[i].x;
            s->vy = k->y - old[i].y;
            if (Abs(s->vx) > 24 || Abs(s->vy) > 24) s->vx = s->vy = 0;      /* it went somewhere else */
            if (old[i].wait) k->wait = old[i].wait - 1;
            /* A ball arrives over a few frames. */
            k->hit = old[i].hit * 0.8f;
            k->way = old[i].way * 0.8f;
            break;
        }
    }
}
static void HitEnemies() {
    float ball = Unit() * 4 * 7.5f * Scale();   /* the push of one thrown ball */
    for (s32 i = 0; i < solidCount; i++) {
        ClaySolid *s = &solids[i];
        Known *k = &known[i];
        if (s->platform) continue;
        k->hit += s->hit;
        k->way += s->hitX;
        if (k->hit < ball * HARD_HIT || k->wait) continue;
        k->wait = BOSS_WAIT;
        k->hit = 0;
        Trace("hit", k->x, k->y);
        g_pGameState->subject->Play(FX_KLAY_BOINK);
        /* A boss keeps its place. */
        if (g_pPlayerState->bossHP) k->e->Send(EV_SHOT, 0, g_pGameState->subject);
        else Shove(k->e, (k->way < 0 ? -5.5f : 5.5f) * Scale(), 1);
    }
}

/* ---- for tests ------------------------------------------------------------ */

/* All the clay there is, in particles: his, and that in the level, seen or not. */
static void CheckTotal() {
    static s32 before;
    s32 unit = Unit(), total = count * unit + pocket + clay_sim_count() + clay_sim_lost();
    for (DefNode *n = g_pGameState->defs; n; n = n->next) if (n->item->type == 7 && !(n->item->flags & DEF_FREE)) total += unit;
    if (total != before) port_log("clay total %d, %d more, frame %d", total, total - before, g_pGameState->frame);
    before = total;
}
/* PORT_CLAY_RAIN=n: so many balls fall next to him. */
static void Rain() {
    static s32 left = -1;
    if (left < 0) left = getenv("PORT_CLAY_RAIN") ? atoi(getenv("PORT_CLAY_RAIN")) : 0;
    Player *p = (Player *)g_pGameState->subject;
    if (!left || p != g_pGameState->player || g_pGameState->frame < 120 || g_pGameState->frame % 6) return;
    left--;
    u8 tint[3];
    AnyColour(tint);
    Emit(p->WorldX() + 100 + rand() % 9, p->WorldY() - 150, 0, 5, tint, 0);
}
static void Report() {
    CheckTotal();
    if (g_pGameState->frame % 50 == 0) port_log("clay frame %d: %d particles, %d awake, fastest %d/1000, %d lost, %d broken", g_pGameState->frame, clay_sim_count(), clay_sim_awake(), (s32)(clay_sim_fastest() * 1000), clay_sim_lost(), clay_sim_broken());
}

/* ---- throwing ------------------------------------------------------------- */

extern "C" int clay_ready() {
    if (!clay_on() || g_pPlayerState->bullets || !g_pGameState->IsPlatformLevel()) return 0;
    Follow();
    return count > 0;
}
extern "C" int clay_again(void *player) { return clay_ready() && (((Player *)player)->pInput->held & shootButton); }

/* Each frame of a level, before the game's own. */
extern "C" void clay_frame() {
    static s32 width, height, stage;
    static u32 last;
    if (!g_pGameState || g_pGameState->paused || g_pGameState->worldFrozen || !g_pGameState->subject) return;
    if (!clay_on() || !g_pGameState->IsPlatformLevel()) return;
    s32 now = StageIndex(g_pGameState) | g_pGameState->level.Level() << 8;
    u8 again = g_pGameState->frame < last;
    last = g_pGameState->frame;
    if (width != g_pGameState->levelRight || height != g_pGameState->levelBottom || stage != now || (again && !died)) {
        width = g_pGameState->levelRight;
        height = g_pGameState->levelBottom;
        stage = now;
        layer = 0;
        clay_sim_reset(width, height);
    }
    if (again) for (s32 i = 0; i < MOST_SHOVED; i++) shoved[i].who = 0;
    if (again) died = solidCount = 0;
    MoveShoved();
    Rain();
    GatherSolids();
    clay_sim_step(solids, solidCount);
    HitEnemies();
    if (clay_sim_count()) KeepLayer();
    Player *p = (Player *)g_pGameState->subject;
    if (p == g_pGameState->player && !p->dying) {
        Rect box;
        p->GetScreenBox(&box);
        s32 taken = clay_sim_take(box.l - 2, box.t, box.r + 2, box.b + 2);
        if (taken) Count(taken);
        /* He throws clay twice as fast as he shoots. */
        if (clay_ready() && p->isShooting && p->holdCount > 1) p->holdCount--;
    }
    if (Tracing()) Report();
}

/* Up throws it high, down rolls it. */
extern "C" int clay_throw(void *player) {
    Player *p = (Player *)player;
    if (!clay_on() || g_pPlayerState->bullets || !g_pGameState->IsPlatformLevel()) return 0;
    if (!clay_ready()) return 1;
    float s = Scale(), way = p->flipX ? -1 : 1, x, y, vx, vy;
    x = p->TransformX(p->x + (p->flipX ? -0x14 : 0x14));
    y = p->TransformY(p->y + p->shotY);
    /* Not into a wall that he stands against. */
    if (g_pGameState->TileAt((s16)(x + way * RADIUS * s), (s16)y) == WALL) x = p->WorldX();
    if (p->pInput->held & PADLup) { vx = way * 2.6f; vy = -8.2f; }
    else if (p->pInput->held & PADLdown) { vx = way * 6; vy = 0.5f; }
    else { vx = way * 7.5f; vy = -3; }
    u8 tint[3];
    AnyColour(tint);
    Emit(x, y, vx * s, vy * s, tint, THROW_WAIT);
    count--;
    Tell();
    NotifyHUD(HUD_CLAY);
    Trace("thrown", x, y);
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
