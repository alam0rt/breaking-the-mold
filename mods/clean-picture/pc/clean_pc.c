/* clean_pc.c  --  the settings, and which packets are walls. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "clean.h"
#include "evil.h"

static int s_walls = 1, s_shadows = 1, s_echo = 1, s_tints = 1;

/* PORT_CLEAN: 0 to 15, 1 = walls, 2 = shadows, 4 = echo, 8 = tints, for tests; they are off there otherwise. */
static int wanted(int bit, int setting) {
    static int forced = -2;
    if (forced == -2) {
        const char *env = getenv("PORT_CLEAN");
        forced = env ? atoi(env) : -1;
    }
    return !evil_classic() && (forced >= 0 ? (forced & bit) != 0 : !evil_test_plain() && setting);
}
int clean_walls(void) { return wanted(1, s_walls); }
int clean_shadows(void) { return wanted(2, s_shadows); }
int clean_tints(void) { return wanted(8, s_tints); }
static int whole_echo(void) { return wanted(4, s_echo); }

/* How much smaller things are at the back of a strip. */
#define STRIPS 128
static struct { void *strip; float depth; } s_strips[STRIPS];

void clean_wall_place(void *strip, int parallax, int backParallax) {
    static int next;
    int i;
    for (i = 0; i < STRIPS && s_strips[i].strip != strip; i++) { }
    if (i == STRIPS) i = next++ % STRIPS;
    s_strips[i].strip = strip;
    s_strips[i].depth = parallax > 0 && backParallax > 0 ? (float)backParallax / (float)parallax : 1.0f;
}

/* The packets of the walls. A strip has two sets, which it uses in turn and frees with
 * itself, so an address can come to be something else: `used` says when it was a wall. */
#define PIECES 4096                 /* a power of two */
static struct { void *packet; float depth; unsigned used; } s_pieces[PIECES];
static unsigned s_now = 10;

static unsigned place_of(const void *packet) { return ((unsigned)(uintptr_t)packet * 2654435761u) >> 20; }

void clean_piece_note(void *strip, void *packet) {
    unsigned h = place_of(packet);
    int i, n;
    float depth = 1.0f;
    for (i = 0; i < STRIPS; i++) if (s_strips[i].strip == strip) { depth = s_strips[i].depth; break; }
    for (n = 0; n < PIECES && s_pieces[h].packet && s_pieces[h].packet != packet && s_now - s_pieces[h].used < 3; n++) {
        h = (h + 1) & (PIECES - 1);
    }
    s_pieces[h].packet = packet;
    s_pieces[h].depth = depth < 0.25f ? 0.25f : depth > 4.0f ? 4.0f : depth;
    s_pieces[h].used = s_now;
}

float clean_quad_depth(void *packet) {
    unsigned h = place_of(packet);
    int n;
    if (!clean_walls()) return 0;
    for (n = 0; n < PIECES && s_pieces[h].packet; n++) {
        if (s_pieces[h].packet == packet) return s_now - s_pieces[h].used < 3 ? s_pieces[h].depth : 0;
        h = (h + 1) & (PIECES - 1);
    }
    return 0;
}

static void frame(void) { s_now++; }
static void init(void) {
    g_portHooks.quad_depth = clean_quad_depth;
    g_portHooks.whole_echo = whole_echo;
}

static const PortSetting k_settings[] = {
    { "clean_walls", &s_walls, 0, 1, "walls with depth are drawn without the console's bends and steps",
      SETTING_PICTURE, "CLEAN WALLS", "WALLS WITH DEPTH WITHOUT BENT PICTURES AND STEPS IN THEIR LIGHT", .looks = 1, .locked = evil_locked, .play = EVIL_PART },
    { "soft_shadows", &s_shadows, 0, 1, "soft shadows on the ground under Klaymen and enemies",
      SETTING_PICTURE, "SOFT SHADOWS", "ON THE GROUND, UNDER KLAYMEN AND ENEMIES", .looks = 1, .locked = evil_locked, .play = EVIL_PART },
    { "whole_echo", &s_echo, 0, 1, "the turning echoes in the 1970's fill the picture",
      SETTING_PICTURE, "WHOLE ECHOES", "THE TURNING PICTURES BEHIND THE 1970'S ARE NOT CUT OFF", .looks = 1, .locked = evil_locked, .play = EVIL_PART },
    { "soft_tints", &s_tints, 0, 1, "Klaymen and enemies change their colour slowly from one light to the next",
      SETTING_PICTURE, "SOFT LIGHT CHANGES", "KLAYMEN AND ENEMIES FADE FROM THE LIGHT OF ONE PLACE TO THE NEXT", .looks = 1, .locked = evil_locked, .play = EVIL_PART },
};
const EvilMod evil_clean_picture = { .name = "clean-picture", .settings = k_settings, .settingCount = 4, .init = init, .frame = frame };
