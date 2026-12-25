/* =============================================================================
 * lights.hh  --  lights for the game's C++ of a mod: any sprite, added to what is behind
 * =============================================================================
 * These are the game's own particles that move differently, so their tables are the game's
 * too, as said here:
 *   @symbol _vt.8Particle D_80010BA8
 *   @symbol _vt.5Light D_80010BA8
 *   @symbol _vt.5Flash D_80010BA8
 * A file with classes of its own that are derived from Light says the same of those.
 * ========================================================================== */
#ifndef LIGHTS_HH
#define LIGHTS_HH
#include "effects.hh"
#include "screen.hh"
#include "memory.h"

enum { ONE = 0x10000 };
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
        x = middle.x - ((box.l + ctx->width / 2) * (scale >> 8) >> 8);
        y = middle.y - ((box.t + ctx->height / 2) * (scale >> 8) >> 8);
    }
    void End() { g_pGameState->Send(EV_REMOVE, 0, this); }
};

/* Grows or shrinks from one size to another, and is gone. */
struct Flash : Light {
    s32 age, length, from, to, wait;
    Flash(u32 id, s16 px, s16 py, s32 far, s32 start, s32 end, s32 steps, s32 later, s16 z = 186) : Light(id, px, py, far, z, start) {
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
#endif
