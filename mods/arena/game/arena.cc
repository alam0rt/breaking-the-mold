/*
 * The Space Arena in the game: the level that is not on the disc, and what happens in
 * its sky. See include/arena.h. It has its own random numbers, not the game's.
 *
 * What is drawn here are the game's own particles that move differently, so their
 * tables are the game's too:
 * @symbol _vt.8Particle D_80010BA8
 * @symbol _vt.5Light D_80010BA8
 * @symbol _vt.6Nebula D_80010BA8
 * @symbol _vt.5Flash D_80010BA8
 * @symbol _vt.5Comet D_80010BA8
 * @symbol _vt.5Flare D_80010BA8
 * @symbol _vt.10EntityBase EntityBase_vtable
 * @symbol _vt.3Sky EntityBase_vtable
 */
#include "game.hh"
#include "effects.hh"
#include "asset_names.hh"
#include "screen.hh"
#include "arena.h"
#include "view.h"
#include "memory.h"

enum { ONE = 0x10000 };

/* ---- which level ---- */

extern "C" { int g_arenaOn; }
extern "C" void arena_seek(u8 *level, u8 *oneBack, u8 *withMovie) {
    g_arenaOn = *level == ARENA_LEVEL && arena_data() != 0;
    if (*level != ARENA_LEVEL) return;
    *level = ARENA_HOST;                    /* without its film and loading picture */
    *oneBack = *withMovie = 0;
}
extern "C" int arena_level(int level) { return g_arenaOn && level == ARENA_HOST ? ARENA_LEVEL : level; }
extern "C" char *arena_id(int level, char *id) {
    static char own[] = "ARNA";
    return g_arenaOn && level == ARENA_HOST ? own : id;
}
static u8 Here(LevelData *level) { return g_arenaOn && level->Level() == ARENA_LEVEL; }

extern "C" void arena_loaded(void *data) {
    LevelData *level = (LevelData *)data;
    const ArenaData *a = Here(level) ? arena_data() : 0;
    if (!a || !level->stage) return;
    level->tileHeader = (TileHeader *)a->header;
    level->tilemaps = (Contents *)a->tilemaps;
    level->layers = (LayerDef *)a->layers;
    level->tileKinds = (TileAttributes *)a->kinds;
    level->objects = (SpawnDef *)a->objects;
    level->zones = (Zone *)a->zones;
    level->tilePixels = (u8 *)a->pixels;
    level->tilePalettes = (u8 *)a->tilePalettes;
    level->tileFlags = (u8 *)a->tileFlags;
    level->palettes = (Contents *)a->palettes;
    level->paletteAnims = (PaletteMotion *)a->paletteMotion;
    level->stageSprites = (u8 *)a->sprites;
    level->movingTiles = 0;
    level->paths = 0;
    level->switchMaps = 0;
}

/* Three quarters of his weight, and he never falls as fast. */
extern "C" int arena_fall(int speed) {
    if (!g_arenaOn) return speed;
    speed -= 0x1400;
    return speed > 0x60000 ? 0x60000 : speed;
}

/* ---- the sky ---- */

static u32 seed = 1997;
static s32 Roll(s32 n) { seed = seed * 1103515245 + 12345; return (s32)((seed >> 16 & 0x7FFF) * n) >> 15; }
static u8 Dim(s32 colour, s32 level) { s32 v = colour * level >> 8; return v < 0 ? 0 : v > 255 ? 255 : v; }
/* 0 to 256 and back, once in `length` steps. */
static s32 Swing(u32 t, s32 length) {
    s32 at = (t % length) * 512 / length;
    return at < 256 ? at : 512 - at;
}

static Point At(s16 x, s16 y) { Point p; p.x = x; p.y = y; return p; }

/* Light in the sky, at a depth of its own. */
struct Light : Particle {
    s32 size; Point middle; u8 red, green, blue;
    Light(u32 id, s16 px, s16 py, s32 far, s16 z, s32 scale) : Particle(id, At(px, py), 0, scale, z, 0) {
        parallax = parallaxY = far;
        /* Particle takes the scale for the place too. */
        SetXform(0);
        SetYform(0);
        scaleX = ONE;
        *(s32 *)&scaleY = ONE;
        size = scale;
        middle = At(px, py);
        drawAlways = 1;
        ctx->SetBlend(1);
        ctx->SetSeeThrough(1);
        ctx->shaded = 1;
        SetHue(128, 128, 128);
        Glow(256);
        allocSize = 900;
    }
    void SetHue(u8 r, u8 g, u8 b) { red = r; green = g; blue = b; }
    void Glow(s32 level) { ctx->SetColour(Dim(red, level), Dim(green, level), Dim(blue, level)); }
    /* These sprites hang from a corner; here they grow from the middle. */
    void Resize(s32 scale) {
        SetBaseScale(scale);
        if (rotation) return;
        x = middle.x - ((box.l + box.r) / 2 * (scale >> 8) >> 8);
        y = middle.y - ((box.t + box.b) / 2 * (scale >> 8) >> 8);
    }
    void End() { g_pGameState->Send(EV_REMOVE, 0, this); }
};

/* Stays, and breathes. */
struct Nebula : Light {
    u32 phase; s32 beat; s32 spin;
    Nebula(u32 id, s16 px, s16 py, s32 far, s16 z, s32 scale, s32 length, s32 round) : Light(id, px, py, far, z, scale) {
        beat = length;
        spin = round;
        phase = Roll(length);
        SetLoops(1);
        SetTick((TickFn)&Nebula::Tick);
        SetEvent((EventFn)&Placed::Ignore);
    }
    void Tick() {
        u32 t = g_pGameState->frame + phase;
        s32 s = Swing(t, beat);
        Update();
        Resize(size + (size >> 4) * s / 256);
        Glow(190 + s * 66 / 256);
        if (spin) rotation = (t / spin) & 0xFFC;
    }
};

/* A star that bursts: a glow that draws together, the burst, a ring that runs away. */
struct Flash : Light {
    s32 age, length, from, to, wait;
    Flash(u32 id, s16 px, s16 py, s32 far, s32 start, s32 end, s32 steps, s32 later) : Light(id, px, py, far, 186, start) {
        age = 0;
        from = start;
        to = end;
        length = steps;
        wait = later;
        SetLoops(1);
        SetTick((TickFn)&Flash::Tick);
        SetEvent((EventFn)&Placed::Ignore);
        ctx->visible = later == 0;
    }
    void Tick() {
        if (wait) {
            if (--wait) return;
            ctx->visible = 1;
        }
        Update();
        if (++age >= length) { End(); return; }
        s32 left = 256 - age * 256 / length, gone = 256 - (left * left >> 8);      /* fast at first */
        Resize(from + ((to - from) >> 8) * gone);
        Glow(age < 3 ? 256 : left * 5 / 4);
    }
};
static u8 HasRoom() { return port_more_has_room(SCREEN->HasRoom(), SCREEN->unitsLeft); }
static void AddLight(Light *l, u8 r, u8 g, u8 b) {
    l->SetHue(r, g, b);
    g_pGameState->Add(l);
}
static void Burst() {
    static const u8 hues[5][3] = { { 150, 140, 150 }, { 90, 130, 190 }, { 190, 110, 70 }, { 90, 180, 130 }, { 170, 80, 190 } };
    const u8 *h = hues[Roll(5)];
    GameState *g = g_pGameState;
    s32 far = 0x1400 + Roll(4) * 0x1000;
    s16 px = ((g->camX * far) >> 16) - g_viewMargin + Roll(VIEW_W + 2 * g_viewMargin);
    s16 py = ((g->camY * far) >> 16) + 10 + Roll(VIEW_H - 70);
    s32 big = 0x12000 + Roll(6) * 0x3800;
    AddLight(new Flash(SPR_FX_UNIVERSE_ENEMA_GLOW, px, py, far, big * 2, 0x4000, 22, 0), h[0], h[1], h[2]);
    AddLight(new Flash(SPR_FX_UNIVERSE_ENEMA_BURST, px, py, far, 0x4000, big, 46, 20), h[0], h[1], h[2]);
    Flash *ring = new Flash(SPR_FX_UNIVERSE_ENEMA_SHOCK, px, py, far, 0x8000, 0x24000 + big / 2, 58, 22);
    AddLight(ring, h[0], h[1], h[2]);
    if (Roll(5) == 0) AddLight(new Flash(SPR_FX_UNIVERSE_ENEMA_BOLT, px, py, far, 0x10000, 0x18000, 14, 24), h[0], h[1], h[2]);
}

/* Crosses the sky, and leaves a trail. */
struct Comet : Light {
    s32 vx, vy, left;
    Comet(s16 px, s16 py, s32 far, s32 dx, s32 dy) : Light(SPR_FX_UNIVERSE_ENEMA_GLOW, px, py, far, 188, 0x14000) {
        vx = dx;
        vy = dy;
        left = 130;
        SetLoops(1);
        SetTick((TickFn)&Comet::Tick);
        SetEvent((EventFn)&Placed::Ignore);
    }
    void Tick() {
        Update();
        s32 fx = (x << 16) + xf + vx, fy = (y << 16) + yf + vy;
        x = fx >> 16;
        xf = fx;
        y = fy >> 16;
        yf = fy;
        if (--left == 0) { End(); return; }
        if ((left & 1) && HasRoom()) AddLight(new Flash(SPR_FX_UNIVERSE_ENEMA_GLOW, x, y, parallax, 0xC000, 0x2000, 26, 0), 70, 110, 170);
    }
};

/* The light of a sun in the lens: each disc is further along the line through the middle. */
struct Flare : Light {
    s32 along, sunX, sunY;
    Flare(u32 id, s16 px, s16 py, s32 far, s32 share, s32 scale) : Light(id, 0, 0, ONE, share == ONE ? 125 : 845, scale) {
        along = share;
        sunX = px;
        sunY = py;
        parallax = parallaxY = ONE;
        depthOfSun = far;
        SetLoops(1);
        SetTick((TickFn)&Flare::Tick);
        SetEvent((EventFn)&Placed::Ignore);
    }
    s32 depthOfSun;
    void Tick() {
        GameState *g = g_pGameState;
        s32 dx = sunX - ((g->camX * depthOfSun) >> 16) - VIEW_W / 2, dy = sunY - ((g->camY * depthOfSun) >> 16) - VIEW_H / 2;
        Update();
        middle = At(g->camX + VIEW_W / 2 + (dx * (along >> 8) >> 8), g->camY + VIEW_H / 2 + (dy * (along >> 8) >> 8));
        Resize(size + (size >> 5) * Swing(g->frame, 90) / 256);
    }
};

struct Sky : EntityBase {
    s32 nextBurst, nextComet;
    Sky() : EntityBase(1) {
        nextBurst = 120;
        nextComet = 500;
        mask = 0;
        SetTick((TickFn)&Sky::Tick);
    }
    void Tick();
};
static void UploadWax(s32 lamp) {
    TileInfo *tiles = g_pGameState->tiles;
    for (s32 i = 0; i < arena_wax_count(lamp); i++) {
        int tile;
        const u8 *px = arena_wax(lamp, i, &tile);
        TileInfo *t = &tiles[tile];
        VramRect r;
        r.x = ((t->tpage & 0xF) << 6) + (t->u >> 2);
        r.y = ((t->tpage & 0x10) << 4) + t->v;
        r.w = 4;
        r.h = 16;
        LoadImage(&r, (void *)px);
    }
}
void Sky::Tick() {
    /* The wax is slow, so a lamp at a time will do. */
    s32 lamp = g_pGameState->frame % 3;
    arena_wax_step(lamp);
    UploadWax(lamp);
    if (--nextBurst <= 0 && HasRoom()) {
        Burst();
        nextBurst = 250 + Roll(350);
    }
    if (--nextComet <= 0 && HasRoom()) {
        GameState *g = g_pGameState;
        s32 far = 0x2000, side = Roll(2) ? 1 : -1;
        s16 px = ((g->camX * far) >> 16) + (side > 0 ? -20 - g_viewMargin : VIEW_W + 20 + g_viewMargin);
        AddLight(new Comet(px, ((g->camY * far) >> 16) + 10 + Roll(80), far, side * (0x28000 + Roll(0x18000)), 0x6000 + Roll(0xC000)), 110, 160, 220);
        nextComet = 900 + Roll(1200);
    }
}

/* At the end of World::MakeLayers, which is also how a stage begins again after a death. */
extern "C" void arena_layers(void *world) {
    GameState *g = g_pGameState;
    if (!Here(&g->level)) return;
    static const struct { u32 id; s16 x, y; s32 far, scale; s16 beat, spin; u8 r, g, b; } still[] = {
        { SPR_FX_UNIVERSE_ENEMA_BURST, 520, 110, 0x1C00, 0x10000, 160, 0, 90, 84, 100 },
        { SPR_PREFIX_UNIVERSE_ENEMA_1, 230, 64, 0x1000, 0x9000, 240, 2, 64, 70, 100 },
    };
    for (u32 i = 0; i < sizeof(still) / sizeof(still[0]); i++) {
        AddLight(new Nebula(still[i].id, still[i].x, still[i].y, still[i].far, 115, still[i].scale, still[i].beat, still[i].spin),
                 still[i].r, still[i].g, still[i].b);
    }
    static const struct { u32 id; s32 along, scale; u8 r, g, b; } flares[] = {
        { SPR_FLARE_DISC_1, ONE, 0xC000, 90, 84, 80 }, { SPR_FLARE_DISC_4, 0x9000, 0x10000, 40, 40, 44 },
        { SPR_FLARE_DISC_5, 0x3000, 0x10000, 40, 44, 40 },
    };
    for (u32 i = 0; i < sizeof(flares) / sizeof(flares[0]); i++) {
        AddLight(new Flare(flares[i].id, 400, 36, 0xA00, flares[i].along, flares[i].scale), flares[i].r, flares[i].g, flares[i].b);
    }
    for (s32 i = 0; i < ARENA_LAMPS; i++) arena_wax_step(i);
    g->AddTicking(new Sky);
}
