/*
 * Clayballs that fall, roll, bounce and pile up, and that Klaymen throws.
 * See include/clay.h.
 *
 * A ball is a circle in level coordinates. All balls are moved together, by
 * whichever of them comes first in a frame. Where one lies is written to its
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
#include "clay.h"

extern "C" void *malloc(u32 size);
extern "C" float sqrtf(float v);
extern "C" char *getenv(const char *name);
extern "C" void port_log(const char *format, ...);
extern "C" void *LookupSpriteById(u32 id);

#define GRAVITY   0.3125f       /* pixels a frame, 50 of which are a second; the original's */
#define TOP_SPEED 9.0f
#define WALL_BOUNCE 0.62f
#define FLOOR_BOUNCE 0.55f
#define ROLL 0.985f             /* what is left of the speed after a frame on the ground */
#define CLAMMY 0.12f            /* how much two balls that touch slow each other down */
#define HARMFUL 2.5f            /* slower than this it does not hurt */
#define RADIUS 7.5f

enum {
    PALE_BALL = 0x7F0C1A70,             /* the ball without its colour; not on the disc */
    WALL = 0x65,
    MOST_BALLS = 512, MOST_CLAY = 999,
    STEP = 4,                           /* no further than this at once, to miss nothing */
    SLEEPY = 20,                        /* frames at rest */
    THROW_WAIT = 14,                    /* frames until a thrown ball can be collected */
    DEF_MADE = 1, DEF_ADDED = 2, DEF_FREE = 0x80
};

static float Abs(float v) { return v < 0 ? -v : v; }

struct ClayBall : Pickup {
    float cx, cy, vx, vy, r, rolled;
    Entity *on; s16 onX;                    /* the platform it lies on, and where that was */
    u16 rest; u8 hangs, harmful, wait;
    ClayBall(SpawnDef *d, u32 image);
    void Tick();
    void Wake() { rest = 0; hangs = 0; }
    u8 Still() { return hangs || rest >= SLEEPY; }
    float Ground(float px, float py);
    void Hit(float slope);
    void Move();
    void Show();
    void Collect();
    void Lose();
};

/* ---- the stock ------------------------------------------------------------ */

/* The game's counter shows whether another game was started or loaded. */
static s32 count, mostSoFar;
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

struct SpriteFile { u16 count, frames; u32 pixels, palette, id; u16 number, first; u32 flags; };

/* The game's ball in shades of grey, so that a tint gives it any colour. */
static u8 *MakePale(u8 *from) {
    enum { HEAD = sizeof(SpriteFile), COLOURS = 256 };
    SpriteFile *f = (SpriteFile *)from;
    if (!f || f->count != 1 || !f->palette) return 0;
    Frame *frames = (Frame *)(from + f->frames + f->first);
    u32 end = 0;
    s32 i;
    for (i = 0; i < f->number; i++) {
        u16 *runs = (u16 *)(from + f->pixels + frames[i].pixels);
        u32 size = 2 + 2 * runs[0];
        for (s32 k = 1; k <= runs[0]; k++) size += runs[k] & 0xFF;
        if (frames[i].pixels + size > end) end = frames[i].pixels + size;
    }
    u32 list = f->number * sizeof(Frame);
    u8 *made = (u8 *)malloc(HEAD + list + COLOURS * 2 + end);
    if (!made) return 0;
    SpriteFile *to = (SpriteFile *)made;
    *to = *f;
    to->id = PALE_BALL;
    to->frames = HEAD;
    to->first = 0;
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
        light = light * 31 / brightest;
        if (light > 31) light = 31;
        if (!light && (old[i] & 0x7FFF)) light = 1;
        pale[i] = old[i] ? (old[i] & 0x8000) | light << 10 | light << 5 | light : 0;
    }
    return made;
}
static u8 *Pale() {
    static u8 *pale;
    if (!pale) pale = MakePale((u8 *)LookupSpriteById(SPR_OBJECT_BALL_COLLECT_ONE));
    return pale;
}
extern "C" void *clay_sprite(unsigned id, void *file) { return !file && id == PALE_BALL ? Pale() : file; }

/* All balls share its pictures in video memory. There is room for twenty such sprites. */
static u32 BallImage() {
    if (!clay_colours() || !Pale()) return SPR_OBJECT_BALL_COLLECT_ONE;
    residentSeqs->Load(PALE_BALL);
    return residentSeqs->FindSlot(PALE_BALL) ? PALE_BALL : SPR_OBJECT_BALL_COLLECT_ONE;
}

/* 128 leaves the pale ball as it is. */
static u8 tints[][3] = {
    {158, 62, 36}, {168, 136, 30}, {66, 138, 44}, {34, 124, 128}, {58, 84, 170}, {122, 60, 158},
    {168, 84, 116}, {150, 142, 126}, {166, 96, 28}
};
static u8 Mixed(s32 tint, u8 light) {
    s32 v = (tint + rand() % 17 - 8) * light / 128;
    return v < 0 ? 0 : v > 255 ? 255 : v;
}

static void Trace(const char *what, ClayBall *b) {
    static int wanted = -1;
    if (wanted < 0) wanted = getenv("PORT_TRACE_PLAYER") != 0;
    if (wanted) port_log("clay %s at %d,%d frame %d, %d left", what, (s32)b->cx, (s32)b->cy, g_pGameState->frame, count);
}

/* ---- one ball ------------------------------------------------------------- */

static float Scale() { return g_pGameState->worldScale / 65536.0f; }

ClayBall::ClayBall(SpawnDef *d, u32 image) : Pickup(d, image, 1, 1) {
    allocSize = 0x458;
    SetTick((TickFn)&ClayBall::Tick);
    ctx->SetBlend(1);
    SetAnimating(0);
    SetFrame(rand() & 7);
    if (image == PALE_BALL) {
        u8 *t = tints[rand() % (sizeof tints / sizeof *tints)];
        SpriteContext *c = ctx;
        c->SetColour(Mixed(t[0], c->r), Mixed(t[1], c->g), Mixed(t[2], c->b));
    }
    r = RADIUS * Scale();
    cx = d->x + 6.5f * Scale();
    cy = d->y + 7.5f * Scale();
    vx = vy = rolled = 0;
    on = 0;
    onX = 0;
    rest = 0;
    harmful = wait = 0;
    /* Over a hole it stays in the air until something touches it, or it would be lost. */
    hangs = g_pGameState->TileAt((s16)cx, (s16)cy) == WALL;
    if (!hangs) {
        hangs = 1;
        for (s32 down = (s32)cy; down < g_pGameState->levelBottom; down += 16) {
            u8 tile = g_pGameState->TileAt((s16)cx, down);
            if (tile == WALL || IsSolid(tile)) {
                hangs = 0;
                break;
            }
        }
    }
    Show();
}

/* Puts the picture, and the record, where the ball is. */
void ClayBall::Show() {
    float s = Scale();
    x = Unscale((s16)(cx - 6.5f * s), scaleX);
    y = Unscale((s16)(cy - 7.5f * s), scaleY);
    boundsValid = 0;
    if (spawn) {
        spawn->x = (s16)(cx - 6.5f * s);
        spawn->y = (s16)(cy - 7.5f * s);
        spawn->area.l = spawn->x - 16;
        spawn->area.r = spawn->x + 16;
        spawn->area.t = spawn->y - 16;
        spawn->area.b = spawn->y + 16;
    }
}

/* The height of the ground there, from the middle of the ball down; far away if there is none. */
float ClayBall::Ground(float px, float py) {
    for (s32 row = (s32)py & ~15; row <= py + r + 2; row += 16) {
        u8 tile = g_pGameState->TileAt((s16)px, row);
        if (tile == WALL) return row;
        if (IsSolid(tile)) return row + 15 - g_pGameState->SlopeHeight(tile, (s32)px);
    }
    return 32000;
}

/* It touches something that rises by `slope` to the right and down: bounces, or rolls on. */
void ClayBall::Hit(float slope) {
    float n = 1 / sqrtf(1 + slope * slope), nx = slope * n, ny = -n;
    float into = vx * nx + vy * ny;
    if (into < 0) {
        float back = -into > 1.2f ? 1 + FLOOR_BOUNCE : 1;
        vx -= back * into * nx;
        vy -= back * into * ny;
        if (-into > HARMFUL && harmful) Play(FX_KLAY_BOINK);
    }
    vx *= ROLL;
    if (Abs(vx) < 0.12f && Abs(slope) < 0.2f) vx = 0;
}

void ClayBall::Move() {
    if (Still()) return;
    float fast = Abs(vx) > Abs(vy) ? Abs(vx) : Abs(vy);
    s32 steps = 1 + (s32)(fast / STEP);
    u8 touched = 0;
    float fromX = cx, fromY = cy;
    for (s32 i = 0; i < steps; i++) {
        cx += vx / steps;
        s32 side = vx > 0 ? 1 : -1;
        if (vx != 0 && g_pGameState->TileAt((s16)(cx + side * r), (s16)cy) == WALL) {
            s32 edge = (s32)(cx + side * r) & ~15;
            cx = side > 0 ? edge - r - 0.1f : edge + 16 + r;
            vx = -vx * WALL_BOUNCE;
        }
        cy += vy / steps;
        if (vy < 0) {
            if (g_pGameState->TileAt((s16)cx, (s16)(cy - r)) == WALL) {
                cy = ((s32)(cy - r) & ~15) + 16 + r;
                vy = -vy * WALL_BOUNCE;
            }
            continue;
        }
        float ground = Ground(cx, cy);
        if (cy + r < ground) continue;
        float a = Ground(cx - 4, cy - 4), b = Ground(cx + 4, cy - 4);
        float slope = Abs(a - ground) < 10 && Abs(b - ground) < 10 ? (b - a) / 8 : 0;
        cy = ground - r;
        Hit(slope);
        touched = 1;
    }
    /* Platforms are not tiles. */
    Entity *under = 0;
    if (vy >= 0 && !touched) under = (Entity *)g_pGameState->SendAt((s16)cx, (s16)(cy + r + 3), 8, EV_FIND_PLATFORM, 0, this);
    if (under) {
        Rect b;
        under->GetScreenBox(&b);
        if (cy < b.t + 4) {
            if (under == on) cx += under->WorldX() - onX;
            onX = under->WorldX();
            cy = b.t - r;
            Hit(0);
        } else under = 0;
    }
    on = under;
    if (cx < r) { cx = r; vx = Abs(vx); }
    if (cx > g_pGameState->levelRight - r) { cx = g_pGameState->levelRight - r; vx = -Abs(vx); }
    if (Abs(vx) + Abs(vy) < HARMFUL) harmful = 0;
    rolled += cx - fromX;
    if (Abs(cx - fromX) + Abs(cy - fromY) < 0.3f && !on) rest++;
    else rest = 0;
    if (rest >= SLEEPY) vx = vy = 0;
}

/* ---- all of them ---------------------------------------------------------- */

static ClayBall *balls[MOST_BALLS];
static s32 ballCount;
static u32 movedAt;
static GameState *movedIn;

static void Gather() {
    ballCount = 0;
    for (TickNode *n = g_pGameState->ticking; n && ballCount < MOST_BALLS; n = n->next)
        if (n->item->tick == (TickFn)&ClayBall::Tick) balls[ballCount++] = (ClayBall *)n->item;
}

/* Two balls cannot be in the same place. One that lies still gives way only to a knock. */
static void Part(ClayBall *a, ClayBall *b) {
    if (a->Still() && b->Still()) return;
    float dx = b->cx - a->cx, dy = b->cy - a->cy, reach = a->r + b->r;
    if (dx > reach || dx < -reach || dy > reach || dy < -reach) return;
    float far = dx * dx + dy * dy;
    if (far >= reach * reach) return;
    if (far < 0.01f) { dx = 0.1f; dy = -0.1f; far = 0.02f; }
    far = sqrtf(far);
    float nx = dx / far, ny = dy / far, deep = reach - far;
    float vx = b->vx - a->vx, vy = b->vy - a->vy;
    float into = vx * nx + vy * ny;
    if (into < -0.8f) { a->Wake(); b->Wake(); }
    float shareA = a->Still() ? 0 : b->Still() ? 1 : 0.5f, shareB = 1 - shareA;
    a->cx -= nx * deep * shareA;
    a->cy -= ny * deep * shareA;
    b->cx += nx * deep * shareB;
    b->cy += ny * deep * shareB;
    if (into >= 0) return;
    float back = into < -1.2f ? 1.4f : 1;
    /* Along the line between them they bounce; sideways they stick a little. */
    float sx = (vx - into * nx) * CLAMMY, sy = (vy - into * ny) * CLAMMY;
    float ix = into * back * nx + sx, iy = into * back * ny + sy;
    a->vx += ix * shareA;
    a->vy += iy * shareA;
    b->vx -= ix * shareB;
    b->vy -= iy * shareB;
}

static void MoveAll() {
    if (movedAt == g_pGameState->frame && movedIn == g_pGameState) return;
    movedAt = g_pGameState->frame;
    movedIn = g_pGameState;
    Gather();
    s32 i, k, pass;
    for (i = 0; i < ballCount; i++) {
        ClayBall *b = balls[i];
        if (b->Still()) continue;
        b->vy += GRAVITY;
        if (b->vy > TOP_SPEED) b->vy = TOP_SPEED;
    }
    for (pass = 0; pass < 2; pass++)
        for (i = 0; i < ballCount; i++)
            for (k = i + 1; k < ballCount; k++) Part(balls[i], balls[k]);
    for (i = 0; i < ballCount; i++) balls[i]->Move();
}
/* What lay on a ball that is taken away has to fall. */
static void WakeAround(ClayBall *from) {
    Gather();
    for (s32 i = 0; i < ballCount; i++) {
        ClayBall *b = balls[i];
        if (!b->hangs && Abs(b->cx - from->cx) < from->r * 3 && Abs(b->cy - from->cy) < from->r * 3) b->rest = 0;
    }
}

/* It is gone from the level: the record can be used for the next ball that is thrown. */
static void GiveBack(ClayBall *b) {
    if (b->spawn) b->spawn->flags |= DEF_FREE;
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
    d->flags = DEF_MADE | DEF_ADDED;
    g_pGameState->AddDef(d);
    return d;
}

void ClayBall::Collect() {
    WakeAround(this);
    g_pPlayerState->AddOrbs(1);
    GiveBack(this);
    FlyTo(0x18, 0x16, 1);
    Play(FX_PICKUP_OBJECT);
}
void ClayBall::Lose() {
    GiveBack(this);
    g_pGameState->Send(EV_REMOVE, 0, this);
}

void ClayBall::Tick() {
    MoveAll();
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
    if (harmful && HitBox(4, EV_SHOT, 0)) {
        harmful = 0;
        vx = -vx * 0.4f;
        vy = -2.5f;
        Sparkle();
        Trace("hit", this);
    }
    if (taken || (!wait && Touches(2))) Collect();
}

extern "C" void *clay_make(void *spawn, int burst) {
    if (!clay_on() || !g_pGameState->IsPlatformLevel()) return 0;
    ClayBall *b = new ClayBall((SpawnDef *)spawn, BallImage());
    if (burst) {
        b->hangs = 0;
        b->vx = (rand() % 200 - 100) / 40.0f;
        b->vy = -2 - rand() % 100 / 40.0f;
        b->wait = THROW_WAIT;
    }
    return b;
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
    if (!clay_ready() || g_pGameState->paused || g_pGameState->worldFrozen) return;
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
    d->x = p->TransformX(p->x + (p->flipX ? -0x14 : 0x14)) - (s16)(6.5f * s);
    d->y = p->TransformY(p->y + p->shotY) - (s16)(7.5f * s);
    /* Not into a wall that he stands against. */
    if (g_pGameState->TileAt(d->x + (s16)((6.5f + way * RADIUS) * s), d->y + (s16)(7.5f * s)) == WALL)
        d->x = p->WorldX() - (s16)(6.5f * s);
    ClayBall *b = (ClayBall *)clay_make(d, 0);
    b->hangs = 0;
    b->harmful = 1;
    b->wait = THROW_WAIT;
    if (p->pInput->held & PADLup) { b->vx = way * 2.6f * s; b->vy = -8.2f * s; }
    else if (p->pInput->held & PADLdown) { b->vx = way * 6 * s; b->vy = 0.5f; }
    else { b->vx = way * 6.5f * s; b->vy = -3.2f * s; }
    g_pGameState->Add(b);
    g_pGameState->AddSolid(b);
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
