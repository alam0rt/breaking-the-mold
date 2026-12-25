/* =============================================================================
 * atmosphere_pc.c  --  FREE FALL in the menu, and the wind
 * =============================================================================
 * The wind is noise through two filters: the faster he falls and the thicker the air, the
 * louder and the higher. It comes in gusts, and not the same on both sides.
 * ========================================================================== */
#include <math.h>
#include "atmosphere.h"
#include "evil.h"
#include "title.h"

static int on(void) { return own_stage_here() == FALL_LEVEL; }
static volatile float s_wind, s_heat;

static void frame(void) {
    static int seen;
    int moves = on() && seen != g_fall.steps;       /* not in a menu */
    seen = g_fall.steps;
    s_wind = moves ? g_fall.wind : 0;
    s_heat = moves ? g_fall.heat : 0;
}

static void sound(short *lr, int frames, int music) {
    static float wind, heat, low[2], band[2], rumble, t;
    static unsigned seed = 1;
    int i, side;
    if (music || (wind < 0.001f && s_wind <= 0)) return;
    for (i = 0; i < frames; i++) {
        float gust, cut;
        wind += (s_wind - wind) * 0.00012f;
        heat += (s_heat - heat) * 0.00012f;
        t += 1.0f / 44100;
        if (t > 1000) t = 0;
        gust = 0.75f + 0.15f * sinf(t * 2.1f) + 0.1f * sinf(t * 5.3f);
        cut = 0.03f + 0.10f * wind * gust;
        for (side = 0; side < 2; side++) {
            float noise, v;
            seed = seed * 1664525u + 1013904223u;
            noise = (float)(int)seed / 2147483648.0f;
            /* A state variable filter: the band around the cut is what whistles. */
            low[side] += cut * band[side];
            band[side] += cut * (noise - low[side] - 0.55f * band[side]);
            if (!side) rumble += (noise - rumble) * 0.012f;
            v = (float)lr[i * 2 + side] + (low[side] * 0.6f + band[side] * 0.5f) * wind * wind * gust * 11000 + rumble * heat * 60000;
            lr[i * 2 + side] = (short)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
    }
}

static void init(void) {
    static const TitleLevel k_level = { FALL_LEVEL, 1, 0, "FREE FALL" };
    title_add_level(&k_level);
}
static const char *unofficial(void) { return on() ? "NOT ON THE DISC" : 0; }
static int more_memory(void) { return on() ? EVIL_MORE_EFFECTS : 0; }
static float muffle(void) { return on() ? g_fall.space : 0; }
const EvilMod evil_atmosphere = { .name = "atmosphere", .more_memory = more_memory, .init = init, .frame = frame, .sound = sound, .muffle = muffle,
                                  .unofficial = unofficial };
